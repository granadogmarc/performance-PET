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

void PrintUsage(const char* programName) {
    std::cout << "Usage: " << programName << " [options]" << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  --input1 <file>       First input ROOT file (required)" << std::endl;
    std::cout << "  --input2 <file>       Second input ROOT file (required)" << std::endl;
    std::cout << "  --label1 <name>       Label for first file (default: Monolithic crystal)" << std::endl;
    std::cout << "  --label2 <name>       Label for second file (default: Segmented crystal)" << std::endl;
    std::cout << "  --output-prefix <str> Output filename prefix (default: first_analysis)" << std::endl;
    std::cout << "  --crystal-bins <n>    Number of bins for crystalID (default: 59)" << std::endl;
    std::cout << "  --layer-bins <n>      Number of bins for layerID (default: 10)" << std::endl;
    std::cout << "  --submodule-bins <n>  Number of bins for submoduleID (default: 59)" << std::endl;
    std::cout << "  --help                Show this help message" << std::endl;
    std::cout << std::endl;
    std::cout << "Example:" << std::endl;
    std::cout << "  " << programName << " --input1 mono.root --input2 seg.root --output-prefix crystal_comparison" << std::endl;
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
    TString label1 = "Monolithic crystal";
    TString label2 = "Segmented crystal";
    TString outputPrefix = "first_analysis";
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
    TTree *hits1 = (TTree*)file1->Get("Hits");
    TTree *singles2 = (TTree*)file2->Get("Singles");
    TTree *hits2 = (TTree*)file2->Get("Hits");

    if (!singles1 || !hits1) {
        std::cerr << "Error: Singles or Hits tree not found in file1." << std::endl;
        file1->Close();
        file2->Close();
        return 1;
    }
    if (!singles2 || !hits2) {
        std::cerr << "Error: Singles or Hits tree not found in file2." << std::endl;
        file1->Close();
        file2->Close();
        return 1;
    }

    std::cout << "Singles and hits from file 1: " << singles1->GetEntries() << ", " << hits1->GetEntries() << std::endl;
    std::cout << "Singles and hits from file 2: " << singles2->GetEntries() << ", " << hits2->GetEntries() << std::endl;

    // Create histograms
    TH1F *hist_crystalID = new TH1F("hist_crystalID", "hist_crystalID", crystalBins, 0, crystalBins - 1);
    hist_crystalID->SetLineColor(kBlue);

    TH1F *hist_crystalID2 = new TH1F("hist_crystalID2", "hist_crystalID2", crystalBins, 0, crystalBins - 1);
    hist_crystalID2->SetLineColor(kRed);
    hist_crystalID2->SetLineStyle(2);

    TH1F *hist_layerID = new TH1F("hist_layerID", "hist_layerID", layerBins, 0, layerBins - 1);
    hist_layerID->SetLineColor(kBlue);

    TH1F *hist_layerID2 = new TH1F("hist_layerID2", "hist_layerID2", layerBins, 0, layerBins - 1);
    hist_layerID2->SetLineColor(kRed);
    hist_layerID2->SetLineStyle(2);

    TH1F *hist_submoduleID = new TH1F("hist_submoduleID", "hist_submoduleID", submoduleBins, 0, submoduleBins - 1);
    hist_submoduleID->SetLineColor(kBlue);

    TH1F *hist_submoduleID2 = new TH1F("hist_submoduleID2", "hist_submoduleID2", submoduleBins, 0, submoduleBins - 1);
    hist_submoduleID2->SetLineColor(kRed);
    hist_submoduleID2->SetLineStyle(2);

    // Branch variables
    Int_t submoduleID = 0, crystalID = 0, layerID = 0;
    Int_t submoduleID2 = 0, crystalID2_val = 0, layerID2 = 0;
    Float_t edep2;

    singles1->SetBranchAddress("submoduleID", &submoduleID);
    singles1->SetBranchAddress("crystalID", &crystalID);
    singles1->SetBranchAddress("layerID", &layerID);

    hits2->SetBranchAddress("submoduleID", &submoduleID2);
    hits2->SetBranchAddress("crystalID", &crystalID2_val);
    hits2->SetBranchAddress("layerID", &layerID2);
    hits2->SetBranchAddress("edep", &edep2);

    int layerID_max = 0, layerID2_max = 0;
    int submoduleID_max = 0, submoduleID2_max = 0;
    int crystalID_max = 0, crystalID2_max = 0;

    // Fill histograms from hits2 (file2)
    Long64_t numEntries = hits2->GetEntries();
    std::cout << "Processing hits from file 2..." << std::endl;
    for (Long64_t i = 0; i < numEntries; ++i) {
        hits2->GetEntry(i);

        if (edep2 != 0) {
            hist_layerID2->Fill(layerID2);
            hist_crystalID2->Fill(crystalID2_val);
            hist_submoduleID2->Fill(submoduleID2);

            if (layerID2 > layerID2_max) layerID2_max = layerID2;
            if (crystalID2_val > crystalID2_max) crystalID2_max = crystalID2_val;
            if (submoduleID2 > submoduleID2_max) submoduleID2_max = submoduleID2;
        }

        if (i % 100000 == 0 && i > 0) {
            std::cout << "  Processed " << i << "/" << numEntries << " entries..." << std::endl;
        }
    }

    // Fill histograms from singles1 (file1)
    numEntries = singles1->GetEntries();
    std::cout << "Processing singles from file 1..." << std::endl;
    for (Long64_t i = 0; i < numEntries; ++i) {
        singles1->GetEntry(i);

        if (layerID > layerID_max) layerID_max = layerID;
        if (crystalID > crystalID_max) crystalID_max = crystalID;
        if (submoduleID > submoduleID_max) submoduleID_max = submoduleID;

        hist_layerID->Fill(layerID);
        hist_crystalID->Fill(crystalID);
        hist_submoduleID->Fill(submoduleID);

        if (i % 100000 == 0 && i > 0) {
            std::cout << "  Processed " << i << "/" << numEntries << " entries..." << std::endl;
        }
    }

    std::cout << "\nMax layer IDs = " << layerID_max << ", " << layerID2_max << std::endl;
    std::cout << "Max crystal IDs = " << crystalID_max << ", " << crystalID2_max << std::endl;
    std::cout << "Max submodule IDs = " << submoduleID_max << ", " << submoduleID2_max << std::endl;

    // Create crystalID canvas
    TCanvas* c1 = new TCanvas("c1");
    hist_crystalID->SetStats(kTRUE);
    hist_crystalID2->SetStats(kTRUE);

    hist_crystalID->Draw("HIST");
    hist_crystalID->GetXaxis()->SetTitle("Crystal ID [A.U.]");
    hist_crystalID->GetYaxis()->SetTitle("Counts");
    hist_crystalID2->Draw("HIST SAME");

    gStyle->SetOptStat("emr");
    TLegend *legend_crystal = new TLegend(0.7, 0.7, 0.9, 0.9);
    legend_crystal->AddEntry(hist_crystalID, label1, "l");
    legend_crystal->AddEntry(hist_crystalID2, label2, "l");
    legend_crystal->Draw();

    c1->Modified();
    c1->Update();
    c1->SaveAs(outputPrefix + "_crystalID.png");

    // Create layerID canvas
    TCanvas* c2 = new TCanvas("c2");
    hist_layerID->SetStats(kTRUE);
    hist_layerID2->SetStats(kTRUE);

    hist_layerID->Draw("HIST");
    hist_layerID->GetXaxis()->SetTitle("Layer ID [A.U.]");
    hist_layerID->GetYaxis()->SetTitle("Counts");
    hist_layerID2->Draw("HIST SAME");

    gStyle->SetOptStat("emr");
    TLegend *legend_layer = new TLegend(0.7, 0.7, 0.9, 0.9);
    legend_layer->AddEntry(hist_layerID, label1, "l");
    legend_layer->AddEntry(hist_layerID2, label2, "l");
    legend_layer->Draw();

    c2->Modified();
    c2->Update();
    c2->SaveAs(outputPrefix + "_layerID.png");

    // Create submoduleID canvas
    TCanvas* c3 = new TCanvas("c3");
    hist_submoduleID->SetStats(kTRUE);
    hist_submoduleID2->SetStats(kTRUE);

    hist_submoduleID->Draw("HIST");
    hist_submoduleID->GetXaxis()->SetTitle("Submodule ID [A.U.]");
    hist_submoduleID->GetYaxis()->SetTitle("Counts");
    hist_submoduleID2->Draw("HIST SAME");

    gStyle->SetOptStat("emr");
    TLegend *legend_submodule = new TLegend(0.7, 0.7, 0.9, 0.9);
    legend_submodule->AddEntry(hist_submoduleID, label1, "l");
    legend_submodule->AddEntry(hist_submoduleID2, label2, "l");
    legend_submodule->Draw();

    c3->Modified();
    c3->Update();
    c3->SaveAs(outputPrefix + "_submoduleID.png");

    std::cout << "\nOutput saved to:" << std::endl;
    std::cout << "  " << outputPrefix << "_crystalID.png" << std::endl;
    std::cout << "  " << outputPrefix << "_layerID.png" << std::endl;
    std::cout << "  " << outputPrefix << "_submoduleID.png" << std::endl;

    // Cleanup
    file1->Close();
    file2->Close();

    delete hist_crystalID;
    delete hist_crystalID2;
    delete hist_layerID;
    delete hist_layerID2;
    delete hist_submoduleID;
    delete hist_submoduleID2;
    delete legend_crystal;
    delete legend_layer;
    delete legend_submodule;
    delete c1;
    delete c2;
    delete c3;

    return 0;
}
