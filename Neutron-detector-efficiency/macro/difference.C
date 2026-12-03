#include <TFile.h>
#include <TH1.h>
#include <TCanvas.h>
#include <TLegend.h>
#include <iostream>
#include <algorithm>

void difference()
{
    // Open files
    TFile *file1 = TFile::Open("simulation_results_geant.root", "READ");
    TFile *file2 = TFile::Open("simulation_results_freya.root", "READ");

    if (!file1 || file1->IsZombie() ||
        !file2 || file2->IsZombie()) {
        std::cerr << "Error opening ROOT files" << std::endl;
        return;
    }

    // Retrieve histograms
    TH1 *source1 = nullptr;
    TH1 *source2 = nullptr;

    file1->GetObject("Efficiency", source1);
    file2->GetObject("Efficiency", source2);

    if (!source1 || !source2) {
        std::cerr << "Histogram not found" << std::endl;
        return;
    }

    // Clone histograms to detach them from files
    TH1 *hist1 = (TH1*)source1->Clone("hist_geant");
    TH1 *hist2 = (TH1*)source2->Clone("hist_freya");

    hist1->SetDirectory(nullptr);
    hist2->SetDirectory(nullptr);

    file1->Close();
    file2->Close();

    // Create canvas
    TCanvas *canvas = new TCanvas("canvas", "Efficiency comparison", 900, 700);

    // Markers and their colors
    hist1->SetLineColor(kBlue);
    hist1->SetMarkerColor(kBlue);

    hist2->SetLineColor(kRed);
    hist2->SetMarkerColor(kRed);

    hist1->SetMarkerStyle(20);
    hist2->SetMarkerStyle(21);

    hist1->SetMarkerSize(0.8);
    hist2->SetMarkerSize(0.8);

    // Draw contours first
    hist1->Draw("HIST");
    hist2->Draw("HIST SAME");

    // Then draw error bars
    hist1->Draw("E1 SAME");
    hist2->Draw("E1 SAME");

    // Legend
    TLegend *legend = new TLegend(0.55, 0.75, 0.88, 0.88);

    legend->AddEntry(hist1, "With Geant4 Cf-decay", "lep");
    legend->AddEntry(hist2, "With LLNL Cf-decay", "lep");

    legend->Draw();

//    canvas->SetLogy();

    canvas->Update();
}
