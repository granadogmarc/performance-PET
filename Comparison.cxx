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
#include <TPaveStats.h>

void PrintUsage(const char* programName) {
    std::cout << "Usage: " << programName << " [options]" << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  --input1 <file>       First input ROOT file (required)" << std::endl;
    std::cout << "  --input2 <file>       Second input ROOT file (required)" << std::endl;
    std::cout << "  --label1 <name>       Label for first file (default: File 1)" << std::endl;
    std::cout << "  --label2 <name>       Label for second file (default: File 2)" << std::endl;
    std::cout << "  --output-prefix <str> Output filename prefix (default: comparison)" << std::endl;
    std::cout << "  --crystal-bins <n>    Number of bins for crystalID (default: 59)" << std::endl;
    std::cout << "  --layer-bins <n>      Number of bins for layerID (default: 10)" << std::endl;
    std::cout << "  --submodule-bins <n>  Number of bins for submoduleID (default: 59)" << std::endl;
    std::cout << "  --help                Show this help message" << std::endl;
    std::cout << std::endl;
    std::cout << "Example:" << std::endl;
    std::cout << "  " << programName << " --input1 mono.root --input2 seg.root --label1 Monolithic --label2 Segmented" << std::endl;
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
    TString inputFile1 = "";
    TString inputFile2 = "";
    TString label1 = "File 1";
    TString label2 = "File 2";
    TString outputPrefix = "comparison";
    int crystalBins = 59;
    int layerBins = 10;
    int submoduleBins = 59;

    // Parse command-line arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            PrintUsage(argv[0]);
            return 0;
        } else if (arg == "--input1" && i + 1 < argc) {
            inputFile1 = argv[++i];
        } else if (arg == "--input2" && i + 1 < argc) {
            inputFile2 = argv[++i];
        } else if (arg == "--label1" && i + 1 < argc) {
            label1 = argv[++i];
        } else if (arg == "--label2" && i + 1 < argc) {
            label2 = argv[++i];
        } else if (arg == "--output-prefix" && i + 1 < argc) {
            outputPrefix = argv[++i];
        } else if (arg == "--crystal-bins" && i + 1 < argc) {
            crystalBins = std::atoi(argv[++i]);
        } else if (arg == "--layer-bins" && i + 1 < argc) {
            layerBins = std::atoi(argv[++i]);
        } else if (arg == "--submodule-bins" && i + 1 < argc) {
            submoduleBins = std::atoi(argv[++i]);
        } else {
            std::cerr << "Unknown option: " << arg << std::endl;
            PrintUsage(argv[0]);
            return 1;
        }
    }

    // Validate required arguments
    if (inputFile1.IsNull() || inputFile2.IsNull()) {
        std::cerr << "Error: Both input files are required." << std::endl;
        PrintUsage(argv[0]);
        return 1;
    }

    // Print configuration
    std::cout << "Configuration:" << std::endl;
    std::cout << "  Input file 1: " << inputFile1 << " (" << label1 << ")" << std::endl;
    std::cout << "  Input file 2: " << inputFile2 << " (" << label2 << ")" << std::endl;
    std::cout << "  Output prefix: " << outputPrefix << std::endl;
    std::cout << "  Crystal bins: " << crystalBins << std::endl;
    std::cout << "  Layer bins: " << layerBins << std::endl;
    std::cout << "  Submodule bins: " << submoduleBins << std::endl;
    std::cout << std::endl;

    // Open files
    TFile *file1 = TFile::Open(inputFile1);
    TFile *file2 = TFile::Open(inputFile2);

    if (!file1 || file1->IsZombie()) {
        std::cerr << "Error: Unable to open file1 or file1 is corrupted: " << inputFile1 << std::endl;
        return 1;
    }
    if (!file2 || file2->IsZombie()) {
        std::cerr << "Error: Unable to open file2 or file2 is corrupted: " << inputFile2 << std::endl;
        file1->Close();
        return 1;
    }

    TTree *singles1 = (TTree*)file1->Get("Singles");
    TTree *singles2 = (TTree*)file2->Get("Singles");

    if (!singles1 || !singles2) {
        std::cerr << "Error: Singles tree not found in one or both files." << std::endl;
        file1->Close();
        file2->Close();
        return 1;
    }

    std::cout << "Singles entries: file1=" << singles1->GetEntries()
              << ", file2=" << singles2->GetEntries() << std::endl;

    // Create histograms
    TH1F* hist_subModuleID1 = new TH1F("subModuleID1", "subModuleID1", submoduleBins, 0, submoduleBins - 1);
    TH1F* hist_crystalID1 = new TH1F("crystalID1", "crystalID1", crystalBins, 0, crystalBins - 1);
    TH1F* hist_layerID1 = new TH1F("layerID1", "layerID1", layerBins, 0, layerBins - 1);

    TH1F* hist_subModuleID2 = new TH1F("subModuleID2", "subModuleID2", submoduleBins, 0, submoduleBins - 1);
    TH1F* hist_crystalID2 = new TH1F("crystalID2", "crystalID2", crystalBins, 0, crystalBins - 1);
    TH1F* hist_layerID2 = new TH1F("layerID2", "layerID2", layerBins, 0, layerBins - 1);

    // Set up branch addresses
    Long64_t numEntries1 = singles1->GetEntries();
    Long64_t numEntries2 = singles2->GetEntries();

    int subModuleID1, crystalID1_val, layerID1_val;
    int subModuleID2, crystalID2_val, layerID2_val;
    Float_t energy1, energy2;

    singles1->SetBranchAddress("submoduleID", &subModuleID1);
    singles1->SetBranchAddress("crystalID", &crystalID1_val);
    singles1->SetBranchAddress("layerID", &layerID1_val);
    singles1->SetBranchAddress("energy", &energy1);

    singles2->SetBranchAddress("submoduleID", &subModuleID2);
    singles2->SetBranchAddress("crystalID", &crystalID2_val);
    singles2->SetBranchAddress("layerID", &layerID2_val);
    singles2->SetBranchAddress("energy", &energy2);

    // Fill histograms for file 1
    std::cout << "Processing file 1..." << std::endl;
    for (Long64_t i = 0; i < numEntries1; ++i) {
        singles1->GetEntry(i);
        if (energy1 != 0) {
            hist_subModuleID1->Fill(subModuleID1);
            hist_crystalID1->Fill(crystalID1_val);
            hist_layerID1->Fill(layerID1_val);
        }
        if (i % 100000 == 0 && i > 0) {
            std::cout << "  Processed " << i << "/" << numEntries1 << " entries..." << std::endl;
        }
    }

    // Fill histograms for file 2
    std::cout << "Processing file 2..." << std::endl;
    for (Long64_t i = 0; i < numEntries2; ++i) {
        singles2->GetEntry(i);
        if (energy2 != 0) {
            hist_subModuleID2->Fill(subModuleID2);
            hist_crystalID2->Fill(crystalID2_val);
            hist_layerID2->Fill(layerID2_val);
        }
        if (i % 100000 == 0 && i > 0) {
            std::cout << "  Processed " << i << "/" << numEntries2 << " entries..." << std::endl;
        }
    }

    // Set histogram styles
    hist_subModuleID2->SetLineColor(kRed);
    hist_subModuleID2->SetLineStyle(2);
    hist_crystalID2->SetLineColor(kRed);
    hist_crystalID2->SetLineStyle(2);
    hist_layerID2->SetLineColor(kRed);
    hist_layerID2->SetLineStyle(2);

    // Create and save submoduleID canvas
    TCanvas* c1 = new TCanvas("c1");
    c1->SetLeftMargin(0.15);
    c1->SetBottomMargin(0.15);

    hist_subModuleID1->Draw("HIST");
    hist_subModuleID1->GetXaxis()->SetTitle("subModuleID");
    hist_subModuleID1->GetYaxis()->SetTitle("Counts");
    hist_subModuleID1->GetXaxis()->SetLabelSize(0.04);
    hist_subModuleID1->GetYaxis()->SetLabelSize(0.04);
    hist_subModuleID1->GetXaxis()->SetTitleOffset(1.2);
    hist_subModuleID1->GetYaxis()->SetTitleOffset(1.7);
    hist_subModuleID2->Draw("HIST SAME");

    TLegend *legend1 = new TLegend(0.7, 0.7, 0.9, 0.9);
    legend1->AddEntry(hist_subModuleID1, label1, "l");
    legend1->AddEntry(hist_subModuleID2, label2, "l");
    legend1->Draw();

    // Print statistics
    std::cout << "\nStatistics for subModuleID:" << std::endl;
    std::cout << "  " << label1 << ": Entries=" << hist_subModuleID1->GetEntries()
              << ", Mean=" << hist_subModuleID1->GetMean()
              << ", RMS=" << hist_subModuleID1->GetRMS() << std::endl;
    std::cout << "  " << label2 << ": Entries=" << hist_subModuleID2->GetEntries()
              << ", Mean=" << hist_subModuleID2->GetMean()
              << ", RMS=" << hist_subModuleID2->GetRMS() << std::endl;

    c1->Modified();
    c1->Update();
    c1->SaveAs(outputPrefix + "_subModuleID.png");

    // Create and save crystalID canvas
    TCanvas* c2 = new TCanvas("c2");
    c2->SetLeftMargin(0.15);
    c2->SetBottomMargin(0.15);

    gStyle->SetOptStat(1111);
    hist_crystalID1->SetStats(kTRUE);
    hist_crystalID2->SetStats(kTRUE);

    hist_crystalID1->Draw();
    hist_crystalID1->GetXaxis()->SetTitle("CrystalID");
    hist_crystalID1->GetYaxis()->SetTitle("Counts");
    hist_crystalID1->GetXaxis()->SetLabelSize(0.04);
    hist_crystalID1->GetYaxis()->SetLabelSize(0.04);
    hist_crystalID1->GetXaxis()->SetTitleOffset(1.2);
    hist_crystalID1->GetYaxis()->SetTitleOffset(1.7);
    hist_crystalID2->Draw("SAME");

    TLegend *legend2 = new TLegend(0.7, 0.7, 0.9, 0.9);
    legend2->AddEntry(hist_crystalID1, label1, "l");
    legend2->AddEntry(hist_crystalID2, label2, "l");
    legend2->Draw();

    std::cout << "\nStatistics for crystalID:" << std::endl;
    std::cout << "  " << label1 << ": Entries=" << hist_crystalID1->GetEntries()
              << ", Mean=" << hist_crystalID1->GetMean()
              << ", RMS=" << hist_crystalID1->GetRMS() << std::endl;
    std::cout << "  " << label2 << ": Entries=" << hist_crystalID2->GetEntries()
              << ", Mean=" << hist_crystalID2->GetMean()
              << ", RMS=" << hist_crystalID2->GetRMS() << std::endl;

    c2->Modified();
    c2->Update();
    c2->SaveAs(outputPrefix + "_crystalID.png");

    // Create and save layerID canvas
    TCanvas* c3 = new TCanvas("c3");
    c3->SetLeftMargin(0.15);
    c3->SetBottomMargin(0.15);

    hist_layerID1->Draw("HIST");
    hist_layerID1->GetXaxis()->SetTitle("layerID");
    hist_layerID1->GetYaxis()->SetTitle("Counts");
    hist_layerID1->GetXaxis()->SetLabelSize(0.04);
    hist_layerID1->GetYaxis()->SetLabelSize(0.04);
    hist_layerID1->GetXaxis()->SetTitleOffset(1.2);
    hist_layerID1->GetYaxis()->SetTitleOffset(1.7);
    hist_layerID2->Draw("HIST SAME");

    TLegend *legend3 = new TLegend(0.7, 0.7, 0.9, 0.9);
    legend3->AddEntry(hist_layerID1, label1, "l");
    legend3->AddEntry(hist_layerID2, label2, "l");
    legend3->Draw();

    std::cout << "\nStatistics for layerID:" << std::endl;
    std::cout << "  " << label1 << ": Entries=" << hist_layerID1->GetEntries()
              << ", Mean=" << hist_layerID1->GetMean()
              << ", RMS=" << hist_layerID1->GetRMS() << std::endl;
    std::cout << "  " << label2 << ": Entries=" << hist_layerID2->GetEntries()
              << ", Mean=" << hist_layerID2->GetMean()
              << ", RMS=" << hist_layerID2->GetRMS() << std::endl;

    c3->Modified();
    c3->Update();
    c3->SaveAs(outputPrefix + "_layerID.png");

    std::cout << "\nOutput saved to:" << std::endl;
    std::cout << "  " << outputPrefix << "_subModuleID.png" << std::endl;
    std::cout << "  " << outputPrefix << "_crystalID.png" << std::endl;
    std::cout << "  " << outputPrefix << "_layerID.png" << std::endl;

    // Cleanup
    file1->Close();
    file2->Close();

    delete hist_subModuleID1;
    delete hist_subModuleID2;
    delete hist_crystalID1;
    delete hist_crystalID2;
    delete hist_layerID1;
    delete hist_layerID2;
    delete legend1;
    delete legend2;
    delete legend3;
    delete c1;
    delete c2;
    delete c3;

    return 0;
}
