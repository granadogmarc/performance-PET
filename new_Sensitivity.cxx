#include <iostream>
#include <vector>
#include <string>
#include <cstdlib>
#include <TFile.h>
#include <TTree.h>
#include <TH1F.h>
#include <TCanvas.h>
#include <TGraph.h>
#include <TLegend.h>
#include <TStyle.h>

void PrintUsage(const char* programName) {
    std::cout << "Usage: " << programName << " [options] <file1> [file2] ..." << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  --output <file>       Output PNG file (default: sensitivity_comparison.png)" << std::endl;
    std::cout << "  --activity <value>    Activity in MBq (default: 0.001)" << std::endl;
    std::cout << "  --time <value>        Scanning time in seconds (default: 100000)" << std::endl;
    std::cout << "  --help                Show this help message" << std::endl;
    std::cout << std::endl;
    std::cout << "Input files should contain 'CM' or 'GE' in their names to auto-detect scanner type." << std::endl;
    std::cout << "Files should also contain '25cm' or '100cm' for auto-labeling." << std::endl;
    std::cout << std::endl;
    std::cout << "Example:" << std::endl;
    std::cout << "  " << programName << " --activity 0.001 --time 100000 CM_100cm.root GE_100cm.root" << std::endl;
}

int main(int argc, char** argv) {
    // Default values
    TString outputFile = "sensitivity_comparison.png";
    Double_t activity = 0.001;  // in MBq
    Double_t scanning_time = 100000;  // in seconds
    std::vector<TString> filenames;

    // Parse command-line arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            PrintUsage(argv[0]);
            return 0;
        } else if (arg == "--output" && i + 1 < argc) {
            outputFile = argv[++i];
        } else if (arg == "--activity" && i + 1 < argc) {
            activity = std::atof(argv[++i]);
        } else if (arg == "--time" && i + 1 < argc) {
            scanning_time = std::atof(argv[++i]);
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
    std::cout << "  Activity: " << activity << " MBq" << std::endl;
    std::cout << "  Scanning time: " << scanning_time << " s" << std::endl;
    std::cout << "  Input files: " << filenames.size() << std::endl;
    for (const auto& f : filenames) {
        std::cout << "    - " << f << std::endl;
    }
    std::cout << std::endl;

    TCanvas *c1 = new TCanvas("c1", "Sensitivity Graphs", 800, 600);
    c1->SetGrid();
    bool first = true;
    Double_t globalMaxY = 0;
    int nBins;
    int valBinMax;
    Double_t binSize;

    TLegend *legend = new TLegend(0.1, 0.7, 0.3, 0.9);
    legend->SetTextSize(0.02);

    // GE scanner parameters
    uint32_t nCrystalsTransaxial = 1;
    uint32_t nSubmodulesTransaxial = 4;
    uint32_t nModulesTransaxial = 1;
    uint32_t nRsectorsAngPos = 28;
    uint32_t nModulesAxial = 5;
    uint32_t nSubmodulesAxial = 1;
    uint32_t nCrystalsAxial = 3;
    uint32_t nRsectorsAxial = 1;
    int nLayersRptTransaxial_layer = 4;
    int nLayersRptAxial_layer = 3;

    std::vector<TGraph*> graphs;  // Keep graphs alive

    for (const auto& filename : filenames) {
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

        coincidences->Draw("moduleID1", "", "goff");
        int maxModuleID1 = coincidences->GetMaximum("moduleID1");
        coincidences->Draw("moduleID2", "", "goff");
        int maxModuleID2 = coincidences->GetMaximum("moduleID2");
        int maxModuleID = std::max(maxModuleID1, maxModuleID2);

        if (filename.Contains("CM")) {
            nBins = (32 * (maxModuleID + 1)) * 2 - 1;
            binSize = 0.9;
        } else if (filename.Contains("GE")) {
            nBins = 9 * (maxModuleID + 1) * 2 - 1;
            binSize = 2.78;
        } else {
            std::cout << "Warning: Cannot determine scanner type from filename: " << filename << std::endl;
            std::cout << "Please include 'GE' or 'CM' in the filename." << std::endl;
            file->Close();
            continue;
        }

        valBinMax = nBins * binSize;
        std::cout << "Processing " << filename << std::endl;
        std::cout << "  Number of bins: " << nBins << ", bin max value: " << valBinMax << std::endl;

        Long64_t numEntries = coincidences->GetEntries();
        std::cout << "  Number of coincidences: " << numEntries << std::endl;
        std::cout << "  Sensitivity: " << numEntries * 0.001 / (scanning_time * activity) << " kcps/MBq" << std::endl;

        Double_t ringID;
        TH1F* hist_sensitivity = new TH1F("sensitivity", "Sensitivity", nBins, 0, valBinMax);
        hist_sensitivity->Reset();

        Int_t layerID1, layerID2, crystalID1, crystalID2, moduleID1, moduleID2;
        Int_t rsectorID1, rsectorID2, submoduleID1, submoduleID2;

        coincidences->SetBranchAddress("layerID1", &layerID1);
        coincidences->SetBranchAddress("layerID2", &layerID2);
        coincidences->SetBranchAddress("crystalID1", &crystalID1);
        coincidences->SetBranchAddress("crystalID2", &crystalID2);
        coincidences->SetBranchAddress("moduleID1", &moduleID1);
        coincidences->SetBranchAddress("moduleID2", &moduleID2);
        coincidences->SetBranchAddress("rsectorID1", &rsectorID1);
        coincidences->SetBranchAddress("rsectorID2", &rsectorID2);
        coincidences->SetBranchAddress("submoduleID1", &submoduleID1);
        coincidences->SetBranchAddress("submoduleID2", &submoduleID2);

        for (Long64_t i = 0; i < numEntries; ++i) {
            coincidences->GetEntry(i);

            ringID = -999;
            int ringID1, ringID2;

            if (filename.Contains("CM")) {
                ringID1 = moduleID1 * 32 + submoduleID1;
                ringID2 = moduleID2 * 32 + submoduleID2;
                ringID = (ringID1 == ringID2) ? ringID1 : (ringID1 + ringID2) * 0.5;
            } else if (filename.Contains("GE")) {
                int32_t rsectorAxlID1 = rsectorID1 / nRsectorsAngPos;
                int32_t rsectorAxlID2 = rsectorID2 / nRsectorsAngPos;

                ringID1 = rsectorAxlID1 * nModulesAxial * nSubmodulesAxial * nCrystalsAxial * nLayersRptAxial_layer
                        + (int32_t)(moduleID1 / nModulesTransaxial) * nSubmodulesAxial * nCrystalsAxial * nLayersRptAxial_layer
                        + (int32_t)(submoduleID1 / nSubmodulesTransaxial) * nCrystalsAxial * nLayersRptAxial_layer
                        + (int32_t)(crystalID1 / nCrystalsTransaxial) * nLayersRptAxial_layer;

                ringID2 = rsectorAxlID2 * nModulesAxial * nSubmodulesAxial * nCrystalsAxial * nLayersRptAxial_layer
                        + (int32_t)(moduleID2 / nModulesTransaxial) * nSubmodulesAxial * nCrystalsAxial * nLayersRptAxial_layer
                        + (int32_t)(submoduleID2 / nSubmodulesTransaxial) * nCrystalsAxial * nLayersRptAxial_layer
                        + (int32_t)(crystalID2 / nCrystalsTransaxial) * nLayersRptAxial_layer;

                ringID1 += (int32_t)(layerID1 / nLayersRptTransaxial_layer);
                ringID2 += (int32_t)(layerID2 / nLayersRptTransaxial_layer);

                ringID = ringID1 + ringID2;
            }

            if (ringID != -999) {
                if (filename.Contains("CM")) {
                    hist_sensitivity->Fill(ringID * binSize * 2);
                } else if (filename.Contains("GE")) {
                    hist_sensitivity->Fill(ringID * binSize);
                }
            }

            // Progress indicator
            if (i % 500000 == 0 && i > 0) {
                std::cout << "  Processed " << i << "/" << numEntries << " entries..." << std::endl;
            }
        }

        // Scale the histogram
        hist_sensitivity->Scale(1 / (scanning_time * activity * binSize));

        // Create the graph
        double* x = new double[nBins];
        double* y = new double[nBins];
        for (int i = 1; i <= nBins; ++i) {
            x[i - 1] = hist_sensitivity->GetBinCenter(i) - 0.5 * valBinMax;
            y[i - 1] = hist_sensitivity->GetBinContent(i);
            if (y[i - 1] > globalMaxY) globalMaxY = y[i - 1];
        }

        TGraph* graph = new TGraph(nBins, x, y);
        graphs.push_back(graph);

        graph->SetMarkerStyle(20);
        graph->SetLineWidth(2);

        int color;
        if (filename.Contains("CM")) {
            color = kBlue + 2 * (legend->GetNRows() - 2);
        } else {
            color = kGreen + 2 * legend->GetNRows();
        }
        graph->SetMarkerColor(color);
        graph->SetLineColor(color);
        graph->SetTitle("Sensitivity;Z axis [mm];Sensitivity [cps/(MBq*mm)]");

        if (first) {
            graph->Draw("AP");
            first = false;
        } else {
            graph->Draw("P");
        }

        // Auto-generate legend name
        TString legend_name;
        if (filename.Contains("CM") && filename.Contains("100cm")) {
            legend_name = "ClearMind 100 cm";
        } else if (filename.Contains("CM") && filename.Contains("25cm")) {
            legend_name = "ClearMind 25 cm";
        } else if (filename.Contains("GE") && filename.Contains("100cm")) {
            legend_name = "GE Signa 100 cm";
        } else if (filename.Contains("GE") && filename.Contains("25cm")) {
            legend_name = "GE Signa 25 cm";
        } else if (filename.Contains("CM")) {
            legend_name = "ClearMind";
        } else if (filename.Contains("GE")) {
            legend_name = "GE Signa";
        } else {
            legend_name = filename;
        }
        legend->AddEntry(graph, legend_name, "p");

        graph->GetYaxis()->SetRangeUser(0, globalMaxY * 1.1);

        delete[] x;
        delete[] y;
        delete hist_sensitivity;
        file->Close();
    }

    legend->Draw();
    c1->Modified();
    c1->Update();
    c1->SaveAs(outputFile);

    std::cout << "\nOutput saved to: " << outputFile << std::endl;

    // Cleanup
    for (auto* g : graphs) {
        delete g;
    }
    delete legend;
    delete c1;

    return 0;
}
