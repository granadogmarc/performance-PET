#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <TFile.h>
#include <TTree.h>
#include <TBranch.h>
#include <TH1F.h>
#include <TF1.h>
#include <TCanvas.h>
#include <TKey.h>
#include <TLegend.h>
#include <TStyle.h>
#include <TGraph.h>
#include <TRandom.h>
#include <TLatex.h>

void PrintUsage(const char* programName) {
    std::cout << "Usage: " << programName << " [options]" << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  --input <file>          Input ROOT file (required)" << std::endl;
    std::cout << "  --output <file>         Output PNG file (default: CTR_output.png)" << std::endl;
    std::cout << "  --bins <value>          Number of histogram bins (default: 300)" << std::endl;
    std::cout << "  --range-min <value>     Histogram minimum in ps (default: -150)" << std::endl;
    std::cout << "  --range-max <value>     Histogram maximum in ps (default: 150)" << std::endl;
    std::cout << "  --doi-correction <val>  DOI correction factor in ps/layer (default: 0, disabled)" << std::endl;
    std::cout << "  --true-only             Use only true coincidences (same eventID, no phantom" << std::endl;
    std::cout << "                          Compton/Rayleigh scatter); rejects randoms and scatters" << std::endl;
    std::cout << "  --help                  Show this help message" << std::endl;
}

int main(int argc, char** argv) {
    // Default values
    TString inputFile = "";
    TString outputFile = "CTR_output.png";
    int nBins = 300;
    Double_t rangeMin = -150;
    Double_t rangeMax = 150;
    Double_t doiCorrection = 0.0;  // ps per layer, 0 means disabled
    bool trueOnly = false;         // keep only true (unscattered, non-random) coincidences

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
        } else if (arg == "--bins" && i + 1 < argc) {
            nBins = std::atoi(argv[++i]);
        } else if (arg == "--range-min" && i + 1 < argc) {
            rangeMin = std::atof(argv[++i]);
        } else if (arg == "--range-max" && i + 1 < argc) {
            rangeMax = std::atof(argv[++i]);
        } else if (arg == "--doi-correction" && i + 1 < argc) {
            doiCorrection = std::atof(argv[++i]);
        } else if (arg == "--true-only") {
            trueOnly = true;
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
    std::cout << "  Histogram bins: " << nBins << std::endl;
    std::cout << "  Range: [" << rangeMin << ", " << rangeMax << "] ps" << std::endl;
    std::cout << "  DOI correction: " << (doiCorrection != 0 ? std::to_string(doiCorrection) + " ps/layer" : "disabled") << std::endl;
    std::cout << "  Event selection: " << (trueOnly ? "true coincidences only" : "all coincidences") << std::endl;

    // Open the ROOT file
    TRandom rand;
    TFile *file = TFile::Open(inputFile);
    std::cout << "File opened: " << inputFile << std::endl;

    if (!file || file->IsZombie()) {
        std::cerr << "Error: Unable to open file or file is corrupted: " << inputFile << std::endl;
        return 1;
    }

    TTree *coincidences = (TTree*)file->Get("Coincidences");

    if (!coincidences) {
        std::cerr << "Error: Coincidences tree not found in file." << std::endl;
        file->Close();
        return 1;
    }

    // Fill the histograms
    Long64_t numEntries = 0;

    Double_t time1, time2;
    int layerID1, layerID2;
    TH1F* hist_time_dif = new TH1F("time_dif", "CTR", nBins, rangeMin, rangeMax);
    hist_time_dif->SetDirectory(nullptr);  // we own it; avoid double delete on file->Close()
    hist_time_dif->Reset();

    numEntries = coincidences->GetEntries();

    coincidences->SetBranchAddress("time1", &time1);
    coincidences->SetBranchAddress("time2", &time2);
    coincidences->SetBranchAddress("layerID1", &layerID1);
    coincidences->SetBranchAddress("layerID2", &layerID2);

    // Branches needed to classify true coincidences (same definition as NECR)
    Int_t eventID1 = 0, eventID2 = 0;
    Int_t comptonPhantom1 = 0, comptonPhantom2 = 0;
    Int_t RayleighPhantom1 = 0, RayleighPhantom2 = 0;
    if (trueOnly) {
        const char* requiredBranches[] = {"eventID1", "eventID2",
                                          "comptonPhantom1", "comptonPhantom2",
                                          "RayleighPhantom1", "RayleighPhantom2"};
        for (const char* b : requiredBranches) {
            if (!coincidences->GetBranch(b)) {
                std::cerr << "Error: --true-only requires branch '" << b
                          << "' in the Coincidences tree." << std::endl;
                file->Close();
                return 1;
            }
        }
        coincidences->SetBranchAddress("eventID1", &eventID1);
        coincidences->SetBranchAddress("eventID2", &eventID2);
        coincidences->SetBranchAddress("comptonPhantom1", &comptonPhantom1);
        coincidences->SetBranchAddress("comptonPhantom2", &comptonPhantom2);
        coincidences->SetBranchAddress("RayleighPhantom1", &RayleighPhantom1);
        coincidences->SetBranchAddress("RayleighPhantom2", &RayleighPhantom2);
    }
    Long64_t nUsed = 0;

    std::cout << "Processing " << numEntries << " coincidences..." << std::endl;

    if (numEntries != 0) {
        for (Long64_t i = 0; i < numEntries; ++i) {
            coincidences->GetEntry(i);

            // Progress indicator
            if (i % 100000 == 0 && i > 0) {
                std::cout << "  Processed " << i << "/" << numEntries << " entries..." << std::endl;
            }

            if (trueOnly) {
                bool isRandom  = (eventID1 != eventID2);
                bool isScatter = (comptonPhantom1 != 0 || comptonPhantom2 != 0 ||
                                  RayleighPhantom1 != 0 || RayleighPhantom2 != 0);
                if (isRandom || isScatter) continue;
            }

            double randomNumber = rand.Gaus(0, 1);
            double t_diff;

            if (doiCorrection != 0) {
                // Apply DOI correction
                t_diff = (randomNumber >= 0) ?
                    (time1 - time2) * 1e12 - (layerID1 - layerID2) * doiCorrection :
                    -(time1 - time2) * 1e12 + (layerID1 - layerID2) * doiCorrection;
            } else {
                // No DOI correction
                t_diff = (randomNumber >= 0) ?
                    (time1 - time2) * 1e12 :
                    -(time1 - time2) * 1e12;
            }

            hist_time_dif->Fill(t_diff);
            ++nUsed;
        }

        std::cout << "Coincidences used: " << nUsed << "/" << numEntries
                  << (trueOnly ? " (true only)" : "") << std::endl;
        if (nUsed == 0) {
            std::cerr << "Error: No coincidences passed the selection." << std::endl;
            file->Close();
            return 1;
        }
    } else {
        std::cout << "Warning: No entries found. No coincidences in this file." << std::endl;
        file->Close();
        return 1;
    }

    // Create the canvas
    TCanvas* c1 = new TCanvas("c1");

    c1->SetLeftMargin(0.15);
    c1->SetBottomMargin(0.15);

    hist_time_dif->Fit("gaus");
    TF1 *fitFunc = hist_time_dif->GetFunction("gaus");
    hist_time_dif->SetStats(kFALSE);
    hist_time_dif->Draw("HIST");

    fitFunc->Draw("same");

    // Extract fit parameters
    double mean = fitFunc->GetParameter(1);
    double sigma = fitFunc->GetParameter(2);
    double fwhm = sigma * 2.355;

    // Print results on the plot
    TLatex latex;
    latex.SetNDC();
    latex.SetTextSize(0.04);
    latex.DrawLatex(0.20, 0.85, Form("#mu: %.2f ps", mean));
    latex.DrawLatex(0.20, 0.80, Form("#sigma: %.2f ps", sigma));
    latex.DrawLatex(0.20, 0.75, Form("FWHM: %.2f ps", fwhm));

    hist_time_dif->GetXaxis()->SetTitle("Time difference [ps]");
    hist_time_dif->GetYaxis()->SetTitle("Counts");
    hist_time_dif->GetXaxis()->SetLabelSize(0.04);
    hist_time_dif->GetYaxis()->SetLabelSize(0.04);
    hist_time_dif->GetXaxis()->SetTitleOffset(1.2);
    hist_time_dif->GetYaxis()->SetTitleOffset(1.7);

    c1->Modified();
    c1->Update();
    c1->SaveAs(outputFile);

    // Print results to console
    std::cout << "\n=== CTR Results ===" << std::endl;
    std::cout << "  Mean (mu): " << mean << " ps" << std::endl;
    std::cout << "  Sigma: " << sigma << " ps" << std::endl;
    std::cout << "  FWHM: " << fwhm << " ps" << std::endl;
    std::cout << "Output saved to: " << outputFile << std::endl;

    // Cleanup
    file->Close();
    delete hist_time_dif;
    delete c1;

    return 0;
}
