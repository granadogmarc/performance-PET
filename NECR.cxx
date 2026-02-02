#include <iostream>
#include <sstream>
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
    std::cout << "Usage: " << programName << " [options]" << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  --dir <path>            Input directory (default: ../rootOutput/)" << std::endl;
    std::cout << "  --pattern <pattern>     Filename pattern with {activity} placeholder" << std::endl;
    std::cout << "                          (default: CM_{length}cm_NECR_NEMA_Act{activity}_{date}.root)" << std::endl;
    std::cout << "  --activities <list>     Comma-separated activity values in MBq" << std::endl;
    std::cout << "                          (default: 0.5,1,1.5,2,2.5,3,3.5,4,4.5,5,5.3)" << std::endl;
    std::cout << "  --length <value>        Detector length in cm (default: 100)" << std::endl;
    std::cout << "  --volume <value>        Phantom volume in ml (default: 22656)" << std::endl;
    std::cout << "  --time <value>          Stop time in seconds (default: 1)" << std::endl;
    std::cout << "  --date <string>         Date string for filename (default: 18_04_25)" << std::endl;
    std::cout << "  --output <file>         Output CSV file for results (optional)" << std::endl;
    std::cout << "  --help                  Show this help message" << std::endl;
    std::cout << std::endl;
    std::cout << "Example:" << std::endl;
    std::cout << "  " << programName << " --activities 1,2,3,4,5 --length 100 --volume 22656" << std::endl;
}

std::vector<Double_t> parseActivities(const std::string& activitiesStr) {
    std::vector<Double_t> activities;
    std::stringstream ss(activitiesStr);
    std::string token;
    while (std::getline(ss, token, ',')) {
        activities.push_back(std::atof(token.c_str()));
    }
    return activities;
}

std::string formatActivity(Double_t activity) {
    // Format activity for filename: 0.5 -> "05", 1.5 -> "15", 5.3 -> "53", 1 -> "1"
    if (activity == std::floor(activity)) {
        return std::to_string(static_cast<int>(activity));
    } else {
        // Remove decimal point: 0.5 -> "05", 1.5 -> "15"
        std::ostringstream oss;
        oss << static_cast<int>(activity) << static_cast<int>((activity - std::floor(activity)) * 10);
        return oss.str();
    }
}

int main(int argc, char** argv) {
    gROOT->Reset();

    // Default values
    TString dir = "../rootOutput/";
    std::string detLength = "100";
    std::string dateStr = "18_04_25";
    Double_t volume = 22656;  // in ml
    Double_t StopTime = 1;    // in seconds
    Double_t StartTime = 0.;
    std::string outputFile = "";
    std::vector<Double_t> activities = {0.5, 1, 1.5, 2, 2.5, 3, 3.5, 4, 4.5, 5, 5.3};

    // Parse command-line arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            PrintUsage(argv[0]);
            return 0;
        } else if (arg == "--dir" && i + 1 < argc) {
            dir = argv[++i];
        } else if (arg == "--activities" && i + 1 < argc) {
            activities = parseActivities(argv[++i]);
        } else if (arg == "--length" && i + 1 < argc) {
            detLength = argv[++i];
        } else if (arg == "--volume" && i + 1 < argc) {
            volume = std::atof(argv[++i]);
        } else if (arg == "--time" && i + 1 < argc) {
            StopTime = std::atof(argv[++i]);
        } else if (arg == "--date" && i + 1 < argc) {
            dateStr = argv[++i];
        } else if (arg == "--output" && i + 1 < argc) {
            outputFile = argv[++i];
        } else {
            std::cerr << "Unknown option: " << arg << std::endl;
            PrintUsage(argv[0]);
            return 1;
        }
    }

    // Print configuration
    std::cout << "Configuration:" << std::endl;
    std::cout << "  Input directory: " << dir << std::endl;
    std::cout << "  Detector length: " << detLength << " cm" << std::endl;
    std::cout << "  Phantom volume: " << volume << " ml" << std::endl;
    std::cout << "  Stop time: " << StopTime << " s" << std::endl;
    std::cout << "  Date string: " << dateStr << std::endl;
    std::cout << "  Activities: ";
    for (size_t i = 0; i < activities.size(); ++i) {
        std::cout << activities[i] << (i < activities.size() - 1 ? ", " : "");
    }
    std::cout << " MBq" << std::endl;
    if (!outputFile.empty()) {
        std::cout << "  Output file: " << outputFile << std::endl;
    }
    std::cout << std::endl;

    std::vector<Double_t> trues, scattered, randoms, NECRs;

    for (Double_t Activity : activities) {
        // Build filename based on activity
        TString filename = dir + "CM_" + detLength + "cm_NECR_NEMA_Act" + formatActivity(Activity) + "_" + dateStr + ".root";

        std::cout << "Processing Activity = " << Activity << " MBq" << std::endl;
        std::cout << "  File: " << filename << std::endl;

        TFile *file = TFile::Open(filename, "READ");

        if (!file || file->IsZombie()) {
            std::cerr << "  Error: Unable to open file or file is corrupted: " << filename << std::endl;
            std::cerr << "  Skipping this activity level..." << std::endl;
            continue;
        }

        TTree *Coincidences = (TTree*)file->Get("Coincidences");

        if (!Coincidences) {
            std::cerr << "  Error: Coincidences tree not found in file." << std::endl;
            file->Close();
            delete file;
            continue;
        }

        // Declaration of leaves types
        Int_t RayleighPhantom1, RayleighPhantom2;
        Int_t comptonPhantom1, comptonPhantom2;
        Int_t eventID1, eventID2;

        // Set branch addresses
        Coincidences->SetBranchAddress("RayleighPhantom1", &RayleighPhantom1);
        Coincidences->SetBranchAddress("RayleighPhantom2", &RayleighPhantom2);
        Coincidences->SetBranchAddress("comptonPhantom1", &comptonPhantom1);
        Coincidences->SetBranchAddress("comptonPhantom2", &comptonPhantom2);
        Coincidences->SetBranchAddress("eventID1", &eventID1);
        Coincidences->SetBranchAddress("eventID2", &eventID2);

        // Efficiency calculations
        Double_t nGenerate = (StopTime - StartTime) * Activity * 1000 * volume;
        Int_t nCoin = Coincidences->GetEntries();

        Double_t effCoin = nCoin / nGenerate;
        Double_t err_effCoin = sqrt(effCoin * (1 - effCoin) / nGenerate);

        std::cout << "  ********* Efficiencies ***************" << std::endl;
        std::cout << "  nCoin = " << nCoin << std::endl;
        std::cout << "  nGenerate = " << nGenerate << std::endl;
        std::cout << "  Coincidences = " << effCoin * 100 << " +/- " << err_effCoin * 100 << " %" << std::endl;

        // NECR calculation
        Int_t nrandom = 0;
        Int_t nscatter = 0;
        Int_t ntrue = 0;
        Int_t nentries = Coincidences->GetEntries();

        for (Int_t i = 0; i < nentries; i++) {
            Coincidences->GetEntry(i);

            if (eventID1 != eventID2) {
                // Random coincidence
                ++nrandom;
            } else {
                // True coincidence
                if (comptonPhantom1 == 0 && comptonPhantom2 == 0 &&
                    RayleighPhantom1 == 0 && RayleighPhantom2 == 0) {
                    // True unscattered coincidence
                    ntrue++;
                } else {
                    // True scattered coincidence
                    nscatter++;
                }
            }
        }

        std::cout << "  Entries: " << nentries << ", Random: " << nrandom
                  << ", True: " << ntrue << ", Scattered: " << nscatter << std::endl;

        // NECR = T^2/(T+S+2R), T=true, S=scattered, R=random
        Double_t NECR = (double)ntrue * ntrue / (ntrue + nscatter + 2 * nrandom);
        Double_t err_NECR = 0;
        if (nscatter != 0) {
            err_NECR = sqrt(pow(sqrt(ntrue) * (ntrue * (ntrue + 2 * nscatter + 4 * nrandom) /
                       pow((ntrue + nscatter + 2 * nrandom), 2)), 2) +
                       pow(sqrt(nscatter) / nscatter, 2) +
                       pow(sqrt(nrandom) / nrandom, 2));
        } else {
            err_NECR = sqrt(pow(sqrt(ntrue) * (ntrue * (ntrue + 2 * nscatter + 4 * nrandom) /
                       pow((ntrue + nscatter + 2 * nrandom), 2)), 2) +
                       pow(sqrt(nrandom) / nrandom, 2));
        }

        std::cout << "  ********* Noise equivalent count rate ***************" << std::endl;
        std::cout << "  T = " << ntrue << " +/- " << sqrt(ntrue) << std::endl;
        std::cout << "  S = " << nscatter << " +/- " << sqrt(nscatter) << std::endl;
        std::cout << "  R = " << nrandom << " +/- " << sqrt(nrandom) << std::endl;
        std::cout << "  NECR = " << NECR << " +/- " << err_NECR << std::endl;
        std::cout << std::endl;

        trues.push_back(ntrue);
        scattered.push_back(nscatter);
        randoms.push_back(nrandom);
        NECRs.push_back(NECR);

        file->Close();
        delete file;
    }

    // Print summary arrays
    std::cout << "\n=== Summary ===" << std::endl;

    std::cout << "activities: [";
    for (size_t i = 0; i < activities.size(); ++i) {
        std::cout << activities[i];
        if (i + 1 != activities.size()) std::cout << ", ";
    }
    std::cout << "]" << std::endl;

    std::cout << "trues: [";
    for (size_t i = 0; i < trues.size(); ++i) {
        std::cout << trues[i];
        if (i + 1 != trues.size()) std::cout << ", ";
    }
    std::cout << "]" << std::endl;

    std::cout << "scattered: [";
    for (size_t i = 0; i < scattered.size(); ++i) {
        std::cout << scattered[i];
        if (i + 1 != scattered.size()) std::cout << ", ";
    }
    std::cout << "]" << std::endl;

    std::cout << "randoms: [";
    for (size_t i = 0; i < randoms.size(); ++i) {
        std::cout << randoms[i];
        if (i + 1 != randoms.size()) std::cout << ", ";
    }
    std::cout << "]" << std::endl;

    std::cout << "NECR: [";
    for (size_t i = 0; i < NECRs.size(); ++i) {
        std::cout << NECRs[i];
        if (i + 1 != NECRs.size()) std::cout << ", ";
    }
    std::cout << "]" << std::endl;

    // Write to CSV if output file specified
    if (!outputFile.empty()) {
        std::ofstream csv(outputFile);
        if (csv.is_open()) {
            csv << "Activity_MBq,Trues,Scattered,Randoms,NECR" << std::endl;
            for (size_t i = 0; i < activities.size() && i < trues.size(); ++i) {
                csv << activities[i] << "," << trues[i] << "," << scattered[i]
                    << "," << randoms[i] << "," << NECRs[i] << std::endl;
            }
            csv.close();
            std::cout << "\nResults saved to: " << outputFile << std::endl;
        } else {
            std::cerr << "Warning: Could not open output file: " << outputFile << std::endl;
        }
    }

    return 0;
}
