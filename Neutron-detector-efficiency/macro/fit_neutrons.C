#include <TFile.h>
#include <TTree.h>
#include <TCanvas.h>
#include <TH1D.h>
#include <TF1.h>
#include <TAxis.h>
#include <TLegend.h>
#include <TROOT.h>
#include <TStyle.h>
#include <TMath.h>
#include <TString.h>

#include <iostream>

// ============================================================================
// SETTINGS
// ============================================================================

const char* INPUT_FILE = "results/neutron_spectra_freya.root";

const int N_BINS = 200;

const double E_MIN = 0.0;
const double E_MAX = 0.250; // eV

const double KT_INITIAL = 0.025; // eV

// ============================================================================
// TRUNCATED MAXWELL DISTRIBUTION
// ============================================================================

TF1* MakeDetectedMaxwell(
    const char* name,
    double eMin,
    double eMax,
    double nEntries,
    double binWidth,
    double kTInitial)
{
    TString formula = Form(
        "%g * %g * "
        "(2.0/TMath::Sqrt(TMath::Pi())) * "
        "TMath::Sqrt(x) / TMath::Power([0],1.5) * "
        "TMath::Exp(-x/[0]) / "
        "(TMath::Erf(TMath::Sqrt(%g/[0])) - "
        "(2.0/TMath::Sqrt(TMath::Pi())) * "
        "TMath::Sqrt(%g/[0]) * TMath::Exp(-%g/[0]))",
        nEntries,
        binWidth,
        eMax,
        eMax,
        eMax
    );

    TF1* fit = new TF1(
        name,
        formula.Data(),
        eMin,
        eMax
    );

    fit->SetParameter(0, kTInitial);
    fit->SetParName(0, "kT");
    fit->SetParLimits(0, 1e-6, 10.0);

    fit->SetLineColor(kRed);
    fit->SetLineWidth(2);

    return fit;
}

// ============================================================================
// MAIN
// ============================================================================

void fit_neutrons()
{
    // ------------------------------------------------------------------------
    // ROOT STYLE
    // ------------------------------------------------------------------------

    gStyle->SetOptTitle(1);
    gStyle->SetOptStat(0);

    gStyle->SetTitleAlign(23);
    gStyle->SetTitleFont(42, "");
    gStyle->SetTitleSize(0.045, "");
    gStyle->SetTitleBorderSize(0);

    // ------------------------------------------------------------------------
    // Open ROOT file
    // ------------------------------------------------------------------------

    TFile* file = TFile::Open(
        INPUT_FILE,
        "READ"
    );

    if (!file || file->IsZombie())
    {
        std::cerr << "ERROR: cannot open "
                  << INPUT_FILE << std::endl;
        return;
    }

    // ------------------------------------------------------------------------
    // Get tree
    // ------------------------------------------------------------------------

    TTree* tree = nullptr;

    file->GetObject(
        "neutrons",
        tree
    );

    if (!tree || !tree->GetBranch("detected_energy"))
    {
        std::cerr
            << "ERROR: tree 'neutrons' or branch "
            << "'detected_energy' not found."
            << std::endl;

        file->Close();
        delete file;
        return;
    }

    // ------------------------------------------------------------------------
    // Canvas
    // ------------------------------------------------------------------------

    TCanvas* canvas = new TCanvas(
        "cDetectedNeutrons",
        "Detected neutron energy spectrum",
        900,
        650
    );

    canvas->SetFillColor(kWhite);

    canvas->SetLeftMargin(0.17);
    canvas->SetBottomMargin(0.17);
    canvas->SetRightMargin(0.05);
    canvas->SetTopMargin(0.10);

    canvas->SetTicks(1, 1);

    // ------------------------------------------------------------------------
    // Histogram
    // ------------------------------------------------------------------------

    TH1D* histogram = new TH1D(
        "hDetectedNeutrons",
        "Detected neutron energy spectrum",
        N_BINS,
        E_MIN,
        E_MAX
    );

    histogram->SetStats(false);

    histogram->SetLineColor(kBlack);
    histogram->SetMarkerColor(kBlack);
    histogram->SetMarkerStyle(20);
    histogram->SetMarkerSize(0.8);

    // ------------------------------------------------------------------------
    // Fill histogram (пока гистограмма ещё в gDirectory, tree->Draw сам распакует std::vector)
    // ------------------------------------------------------------------------

    tree->Draw(
        "detected_energy>>hDetectedNeutrons",
        "",
        "goff"
    );

    // Сразу ПОСЛЕ заполнения отвязываем от файла, чтобы file->Close() не удалил её
    histogram->SetDirectory(nullptr);

    // ------------------------------------------------------------------------
    // Histogram title and axis titles
    // ------------------------------------------------------------------------

    histogram->SetTitle(
        "Detected neutron energy spectrum"
    );

    histogram->GetXaxis()->SetTitle(
        "Neutron kinetic energy [eV]"
    );

    histogram->GetYaxis()->SetTitle(
        "Number of neutrons"
    );

    // X axis

    histogram->GetXaxis()->CenterTitle();
    histogram->GetXaxis()->SetTitleFont(42);
    histogram->GetXaxis()->SetTitleSize(0.045);
    histogram->GetXaxis()->SetTitleOffset(1.25);

    histogram->GetXaxis()->SetLabelFont(42);
    histogram->GetXaxis()->SetLabelSize(0.035);
    histogram->GetXaxis()->SetLabelColor(kBlack);

    // Y axis

    histogram->GetYaxis()->CenterTitle();
    histogram->GetYaxis()->SetTitleFont(42);
    histogram->GetYaxis()->SetTitleSize(0.045);
    histogram->GetYaxis()->SetTitleOffset(1.65);

    histogram->GetYaxis()->SetLabelFont(42);
    histogram->GetYaxis()->SetLabelSize(0.035);
    histogram->GetYaxis()->SetLabelColor(kBlack);

    // ------------------------------------------------------------------------
    // Check entries
    // ------------------------------------------------------------------------

    const double entriesInRange = histogram->Integral();

    if (entriesInRange <= 0.0)
    {
        std::cerr
            << "ERROR: no detected-neutron energies "
            << "in the fit range."
            << std::endl;

        file->Close();
        delete file;
        return;
    }

    // ------------------------------------------------------------------------
    // Create Maxwell fit
    // ------------------------------------------------------------------------

    TF1* fit = MakeDetectedMaxwell(
        "fitDetectedNeutrons",
        E_MIN,
        E_MAX,
        entriesInRange,
        histogram->GetBinWidth(1),
        KT_INITIAL
    );

    // ------------------------------------------------------------------------
    // Fit (опция "0" запрещает автоматическую отрисовку при фитировании,
    // чтобы мы сами задали порядок слоёв ниже)
    // ------------------------------------------------------------------------

    histogram->Fit(
        fit,
        "R0"
    );

    // ------------------------------------------------------------------------
    // Draw histogram first, then fit ON TOP of it
    // ------------------------------------------------------------------------

    canvas->cd();

    // 1. Сначала рисуем гистограмму (она задаст оси и нарисует чёрные точки)
    histogram->Draw("E1");

    // 2. Затем рисуем фит с опцией "same" — он ляжет поверх точек гистограммы
    fit->Draw("same");

    // ------------------------------------------------------------------------
    // Legend
    // ------------------------------------------------------------------------

    TLegend* legend = new TLegend(
        0.58,
        0.72,
        0.90,
        0.87
    );

    legend->SetBorderSize(1);
    legend->SetLineColor(kBlack);
    legend->SetLineWidth(1);

    legend->SetFillColor(kWhite);
    legend->SetFillStyle(1001);

    legend->SetTextColor(kBlack);
    legend->SetTextFont(42);
    legend->SetTextSize(0.032);

    legend->AddEntry(
        histogram,
        "Detected neutrons",
        "lep"
    );

    legend->AddEntry(
        fit,
        Form(
            "Maxwell fit (kT = %.4g eV)",
            fit->GetParameter(0)
        ),
        "l"
    );

    legend->Draw();

    // ------------------------------------------------------------------------
    // Update canvas
    // ------------------------------------------------------------------------

    canvas->Modified();
    canvas->Update();

    // ------------------------------------------------------------------------
    // Fit results
    // ------------------------------------------------------------------------

    const double chi2NDF =
        fit->GetNDF() > 0
        ? fit->GetChisquare() / fit->GetNDF()
        : 0.0;

    std::cout << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "       DETECTED NEUTRON SPECTRUM" << std::endl;
    std::cout << "========================================" << std::endl;

    std::cout
        << "Entries in fit range = "
        << entriesInRange
        << std::endl;

    std::cout
        << "kT = "
        << fit->GetParameter(0)
        << " +/- "
        << fit->GetParError(0)
        << " eV"
        << std::endl;

    std::cout
        << "Chi2/NDF = "
        << chi2NDF
        << std::endl;

    std::cout << "========================================" << std::endl;

    // ------------------------------------------------------------------------
    // Close file (теперь безопасно, гистограмма отвязана)
    // ------------------------------------------------------------------------

    file->Close();
    delete file;
}
