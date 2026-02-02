#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <TFile.h>
#include <TTree.h>
#include <TBranch.h>
#include <TH1F.h>
#include <TCanvas.h>
#include <TKey.h>
#include <TLegend.h>
#include <TStyle.h>
#include <TGraph.h>

void PrintUsage(const char* programName) {
    std::cout << "Usage: " << programName << " [options]" << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  --input <file>      Input ROOT file (required)" << std::endl;
    std::cout << "  --output <file>     Output PNG file (default: sensitivity_output.png)" << std::endl;
    std::cout << "  --activity <value>  Activity in MBq (default: 0.01)" << std::endl;
    std::cout << "  --time <value>      Scanning time in seconds (default: 100000)" << std::endl;
    std::cout << "  --bins <value>      Number of histogram bins (default: 180)" << std::endl;
    std::cout << "  --binsize <value>   Bin size in mm (default: 2.78)" << std::endl;
    std::cout << "  --scanner <type>    Scanner type: GE or CM (default: GE)" << std::endl;
    std::cout << "  --help              Show this help message" << std::endl;
}

void PrintBranches(TTree *tree) {
    std::cout << "Tree: " << tree->GetName() << std::endl;
    TObjArray *branches = tree->GetListOfBranches();
    for (int i = 0; i < branches->GetEntries(); ++i) {
        TBranch *branch = (TBranch*)branches->At(i);
        std::cout << "  Branch: " << branch->GetName() << std::endl;
    }
}

int main(int argc, char** argv) {
    // Default values
    TString inputFile = "";
    TString outputFile = "sensitivity_output.png";
    Double_t activity = 0.01;      // in MBq
    Double_t scanning_time = 100000; // in seconds
    int nBins = 180;
    Double_t binSize = 2.78;
    TString scannerType = "GE";

    // Parse command-line arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            PrintUsage(argv[0]);
            return 0;
        } else if (arg == "--input" && i + 1 < argc) {
            inputFile = argv[++i];
        } else if (arg == "--output" && i + 1 < argc) {
            outputFile = argv[++i];
        } else if (arg == "--activity" && i + 1 < argc) {
            activity = std::atof(argv[++i]);
        } else if (arg == "--time" && i + 1 < argc) {
            scanning_time = std::atof(argv[++i]);
        } else if (arg == "--bins" && i + 1 < argc) {
            nBins = std::atoi(argv[++i]);
        } else if (arg == "--binsize" && i + 1 < argc) {
            binSize = std::atof(argv[++i]);
        } else if (arg == "--scanner" && i + 1 < argc) {
            scannerType = argv[++i];
        } else {
            std::cerr << "Unknown option: " << arg << std::endl;
            PrintUsage(argv[0]);
            return 1;
        }
    }

    // Validate required arguments
    if (inputFile.IsNull()) {
        std::cerr << "Error: Input file is required." << std::endl;
        PrintUsage(argv[0]);
        return 1;
    }

    // Print configuration
    std::cout << "Configuration:" << std::endl;
    std::cout << "  Input file: " << inputFile << std::endl;
    std::cout << "  Output file: " << outputFile << std::endl;
    std::cout << "  Activity: " << activity << " MBq" << std::endl;
    std::cout << "  Scanning time: " << scanning_time << " s" << std::endl;
    std::cout << "  Bins: " << nBins << std::endl;
    std::cout << "  Bin size: " << binSize << " mm" << std::endl;
    std::cout << "  Scanner type: " << scannerType << std::endl;

    // Open the ROOT file
    TFile *file = TFile::Open(inputFile);

    if (!file || file->IsZombie()) {
        std::cerr << "Error: Unable to open file or file is corrupted: " << inputFile << std::endl;
        return 1;
    }

    TTree *singles = (TTree*)file->Get("Singles");
    TTree *coincidences = (TTree*)file->Get("Coincidences");

    if (!coincidences) {
        std::cerr << "Error: Coincidences tree not found in file." << std::endl;
        file->Close();
        return 1;
    }

    // Fill the histograms
    Long64_t numEntries = 0;

    int moduleID1, columnID1, rowID1, ringID1, crystalID1;
    int moduleID2, columnID2, rowID2, ringID2, crystalID2;

    TH1F* hist_sensitivity = new TH1F("sensitivity", "Sensitivity", nBins, 0, (nBins - 1) * binSize);
    hist_sensitivity->Reset();
    numEntries = coincidences->GetEntries();

    coincidences->SetBranchAddress("moduleID1", &moduleID1);
    coincidences->SetBranchAddress("moduleID2", &moduleID2);
    coincidences->SetBranchAddress("submoduleID1", &columnID1);
    coincidences->SetBranchAddress("submoduleID2", &columnID2);
    coincidences->SetBranchAddress("crystalID1", &crystalID1);
    coincidences->SetBranchAddress("crystalID2", &crystalID2);

    std::cout << "Processing " << numEntries << " coincidences..." << std::endl;

    if (numEntries != 0) {
        for (Long64_t i = 0; i < numEntries; ++i) {
            coincidences->GetEntry(i);

            if (scannerType == "GE") {
                ringID1 = moduleID1 * 9 + columnID1 * 3 + crystalID1;
                ringID2 = moduleID2 * 9 + columnID2 * 3 + crystalID2;
            } else if (scannerType == "CM") {
                ringID1 = moduleID1 * 32 + columnID1;
                ringID2 = moduleID2 * 32 + columnID2;
            } else {
                std::cerr << "Error: Unknown scanner type: " << scannerType << std::endl;
                file->Close();
                return 1;
            }

            if (ringID1 == ringID2) {
                hist_sensitivity->Fill(ringID1);
            } else {
                Double_t ringID = (ringID1 + ringID2) * 0.5;
                hist_sensitivity->Fill(ringID * binSize * 2);
            }

            // Progress indicator
            if (i % 100000 == 0 && i > 0) {
                std::cout << "  Processed " << i << "/" << numEntries << " entries..." << std::endl;
            }
        }
    }

    // Create arrays for TGraph
    double x[nBins];
    double y[nBins];

    for (int i = 1; i <= nBins; ++i) {
        x[i - 1] = hist_sensitivity->GetBinCenter(i);
        y[i - 1] = hist_sensitivity->GetBinContent(i) / (scanning_time * activity);
    }

    TGraph* graph = new TGraph(nBins, x, y);

    // Create the canvas
    TCanvas* c1 = new TCanvas("c1");

    c1->SetLeftMargin(0.15);
    c1->SetBottomMargin(0.15);

    hist_sensitivity->Scale(1 / (scanning_time * activity));
    hist_sensitivity->Draw("HIST");

    hist_sensitivity->GetXaxis()->SetTitle("Ring number");
    hist_sensitivity->GetYaxis()->SetTitle("Sensitivity [cps/MBq]");
    hist_sensitivity->GetXaxis()->SetLabelSize(0.04);
    hist_sensitivity->GetYaxis()->SetLabelSize(0.04);
    hist_sensitivity->GetXaxis()->SetTitleOffset(1.2);
    hist_sensitivity->GetYaxis()->SetTitleOffset(1.7);

    c1->Modified();
    c1->Update();
    c1->SaveAs(outputFile);

    std::cout << "Output saved to: " << outputFile << std::endl;

    // Cleanup
    file->Close();
    delete hist_sensitivity;
    delete graph;
    delete c1;

    return 0;
}
