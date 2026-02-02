#include <iostream>
#include <vector>
#include <string>
#include <cstdlib>
#include <TROOT.h>
#include <fstream>
#include <TFile.h>
#include <TTree.h>
#include <TBranch.h>
#include <TH1F.h>
#include <TCanvas.h>
#include <TKey.h>
#include <TLegend.h>
#include <TStyle.h>

void PrintUsage(const char* programName) {
    std::cout << "Usage: " << programName << " [options] <file1> [file2] ..." << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  --output <file>       Output PNG file (default: DOI_output.png)" << std::endl;
    std::cout << "  --bins <value>        Number of histogram bins (default: 25)" << std::endl;
    std::cout << "  --range-max <value>   Histogram maximum in mm (default: 24)" << std::endl;
    std::cout << "  --scale <value>       Scale factor for layerID (default: 1.0)" << std::endl;
    std::cout << "  --labels <list>       Comma-separated legend labels (default: auto from filename)" << std::endl;
    std::cout << "  --help                Show this help message" << std::endl;
    std::cout << std::endl;
    std::cout << "Example:" << std::endl;
    std::cout << "  " << programName << " --bins 25 --output DOI_compare.png file1.root file2.root" << std::endl;
}

std::vector<std::string> parseLabels(const std::string& labelsStr) {
    std::vector<std::string> labels;
    std::stringstream ss(labelsStr);
    std::string token;
    while (std::getline(ss, token, ',')) {
        labels.push_back(token);
    }
    return labels;
}

std::string extractLabel(const TString& filename) {
    // Extract material name from filename
    if (filename.Contains("PbWO4")) return "PbWO4";
    if (filename.Contains("LYSO")) return "LYSO";
    if (filename.Contains("BGO")) return "BGO";
    if (filename.Contains("LSO")) return "LSO";
    if (filename.Contains("NaI")) return "NaI";
    // Default: use part of filename
    TString base = filename;
    if (base.Contains("/")) {
        base = base(base.Last('/') + 1, base.Length());
    }
    base.ReplaceAll(".root", "");
    return std::string(base.Data());
}

int main(int argc, char** argv) {
    // Default values
    TString outputFile = "DOI_output.png";
    int nBins = 25;
    Double_t rangeMax = 24;
    Double_t scaleFactor = 1.0;
    std::vector<std::string> labels;
    std::vector<TString> filenames;

    // Parse command-line arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            PrintUsage(argv[0]);
            return 0;
        } else if (arg == "--output" && i + 1 < argc) {
            outputFile = argv[++i];
        } else if (arg == "--bins" && i + 1 < argc) {
            nBins = std::atoi(argv[++i]);
        } else if (arg == "--range-max" && i + 1 < argc) {
            rangeMax = std::atof(argv[++i]);
        } else if (arg == "--scale" && i + 1 < argc) {
            scaleFactor = std::atof(argv[++i]);
        } else if (arg == "--labels" && i + 1 < argc) {
            labels = parseLabels(argv[++i]);
            ++i;
        } else if (arg[0] != '-') {
            // Positional argument (filename)
            filenames.push_back(argv[i]);
        } else {
            std::cerr << "Unknown option: " << arg << std::endl;
            PrintUsage(argv[0]);
            return 1;
        }
    }

    // Validate arguments
    if (filenames.empty()) {
        std::cerr << "Error: At least one input file is required." << std::endl;
        PrintUsage(argv[0]);
        return 1;
    }

    // Print configuration
    std::cout << "Configuration:" << std::endl;
    std::cout << "  Output file: " << outputFile << std::endl;
    std::cout << "  Bins: " << nBins << std::endl;
    std::cout << "  Range: [0, " << rangeMax << "] mm" << std::endl;
    std::cout << "  Scale factor: " << scaleFactor << std::endl;
    std::cout << "  Input files: " << filenames.size() << std::endl;
    for (const auto& f : filenames) {
        std::cout << "    - " << f << std::endl;
    }
    std::cout << std::endl;

    TCanvas *c1 = new TCanvas("c1", "DOI Comparison", 800, 600);
    c1->SetGrid();
    bool first = true;

    Int_t layerID1;
    int color;
    int colorIndex = 0;
    int colors[] = {kBlue, kRed, kGreen + 2, kMagenta, kOrange, kCyan + 2};
    int nColors = sizeof(colors) / sizeof(colors[0]);

    TLegend *legend = new TLegend(0.7, 0.7, 0.9, 0.9);
    legend->SetTextSize(0.03);

    std::vector<TH1F*> histograms;  // Keep histograms alive

    for (size_t fileIdx = 0; fileIdx < filenames.size(); ++fileIdx) {
        const auto& filename = filenames[fileIdx];

        TFile *file = TFile::Open(filename);
        if (!file || file->IsZombie()) {
            std::cerr << "Error: Unable to open file " << filename << " or it is corrupted." << std::endl;
            continue;
        }

        TTree *coincidences = (TTree*)file->Get("Coincidences");
        if (!coincidences) {
            std::cerr << "Error: Coincidences tree not found in " << filename << std::endl;
            file->Close();
            continue;
        }

        Long64_t numEntries = coincidences->GetEntries();

        TString histName = Form("DOI_%zu", fileIdx);
        TH1F* hist_DOI = new TH1F(histName, "DOI", nBins, 0, rangeMax);
        hist_DOI->SetDirectory(0);  // Detach from file
        histograms.push_back(hist_DOI);

        coincidences->SetBranchAddress("layerID1", &layerID1);

        std::cout << "Processing " << filename << " (" << numEntries << " entries)..." << std::endl;

        for (Long64_t i = 0; i < numEntries; ++i) {
            coincidences->GetEntry(i);
            hist_DOI->Fill(layerID1 * scaleFactor);
        }

        // Set color
        color = colors[colorIndex % nColors];
        colorIndex++;

        hist_DOI->SetLineColor(color);
        hist_DOI->SetLineWidth(2);
        hist_DOI->SetTitle("DOI;DOI [mm];Counts");
        hist_DOI->SetStats(kFALSE);

        if (first) {
            hist_DOI->Draw();
            first = false;
        } else {
            hist_DOI->Draw("same");
        }

        // Print statistics
        std::cout << "  Statistics for " << filename << ":" << std::endl;
        std::cout << "    Entries: " << hist_DOI->GetEntries() << std::endl;
        std::cout << "    Mean: " << hist_DOI->GetMean() << std::endl;
        std::cout << "    RMS: " << hist_DOI->GetRMS() << std::endl;
        std::cout << "    StdDev: " << hist_DOI->GetStdDev() << std::endl;
        std::cout << "    Underflow: " << hist_DOI->GetBinContent(0) << std::endl;
        std::cout << "    Overflow: " << hist_DOI->GetBinContent(hist_DOI->GetNbinsX() + 1) << std::endl;

        // Find mode
        int modeBin = hist_DOI->GetMaximumBin();
        double modeValue = hist_DOI->GetXaxis()->GetBinCenter(modeBin);
        std::cout << "    Mode: " << modeValue << std::endl;

        // Calculate percentiles
        const double lowerPercentile = 0.25;
        const double upperPercentile = 0.75;
        double x_lower = 0.0, x_upper = 0.0;
        hist_DOI->GetQuantiles(1, &x_lower, &lowerPercentile);
        hist_DOI->GetQuantiles(1, &x_upper, &upperPercentile);
        std::cout << "    25th percentile: " << x_lower << std::endl;
        std::cout << "    75th percentile: " << x_upper << std::endl;
        std::cout << "    IQR (spread of middle 50%): " << x_upper - x_lower << std::endl;
        std::cout << std::endl;

        // Normalize histogram
        if (numEntries > 0) {
            hist_DOI->Scale(1.0 / numEntries);
        }

        // Get legend label
        std::string legendLabel;
        if (fileIdx < labels.size()) {
            legendLabel = labels[fileIdx];
        } else {
            legendLabel = extractLabel(filename);
        }
        legend->AddEntry(hist_DOI, legendLabel.c_str(), "L");

        file->Close();
    }

    legend->Draw();

    c1->Modified();
    c1->Update();
    c1->SaveAs(outputFile);

    std::cout << "Output saved to: " << outputFile << std::endl;

    // Cleanup
    for (auto* h : histograms) {
        delete h;
    }
    delete legend;
    delete c1;

    return 0;
}
