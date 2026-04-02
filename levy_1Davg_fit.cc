//20250523: loop for different ktbins, events
//Read information data of kt mean, bim, cent from outputfile from RhoDis.C
//20250527: run for all files in the list



// Standard Library
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

// ROOT Core
#include <TCanvas.h>
#include <TFile.h>
#include <TF1.h>
#include <TGraph2D.h>
#include <TGraphErrors.h>
#include <TH1.h>
#include <TH2.h>
#include <TLine.h>
#include <TMath.h>
#include <TVector3.h>

// ROOT Graphics and UI
#include <TLatex.h>
#include <TLegend.h>
#include <TEllipse.h>

// ROOT Math
#include <Math/Factory.h>
#include <Math/Functor.h>

// Levy reader
#include "Levy_proj_reader.h"
#include "infoDataRead.h"

using namespace std;

Levy_reader* myLevy_reader;

double fit_min = 1.0;
double fit_max = 200.;

const int NPAR = 3; //alpha, R, N
int NDF; // For tracking the number of degrees of freedom in the fit



//centtrality bins define
const int kCentBin = 10;
const char* centName[10] = {"0-10%","0-5%","5-10%","10-15%","15-20%","20-25%","25-30%","30-35%","35-40%","40-100%"};//from the centrality set, 1: 0-5%; 2: 5-10%;


//defines for kT bins
// const int kKtBin = 10;
//Float_t  ktbd[kKtBin+1]={0.175, 0.225, 0.275, 0.325, 0.375, 0.425, 0.475, 0.525, 0.575, 0.625, 0.675};
Float_t  ktbd[kKtBin+1]={0.175, 0.225, 0.275, 0.325, 0.375, 0.425, 1.0};//merge high kTs, 6


//files directory
const std::string Dir = "/users/huang/Comparison_EPOS3/RhoDis_Measure/";//Yan input
TString outDir("1DFit/test");//Yan output




int EvtNum = 30;


TH1* histogram;

double LevyAvg1DFunc(const double *x, const double *par)
{
  double alpha = par[0];
  double R = par[1];
  double N = par[2];
  double Rcc = (R*pow(2.,1./alpha));
  return (2.*N/Rcc)*(myLevy_reader->getValue_3d(alpha, x[0]/Rcc));
}

double myChi2(const double *params)
{
  NDF = 0;
  double chi2 = 0.0;
  double integral = histogram->Integral();
  for (int ibin = 1; ibin <= histogram->GetNbinsX(); ++ibin)
  {
    double x = histogram->GetXaxis()->GetBinCenter(ibin);
    if(x > fit_max || x < fit_min) continue;
    double binwidth = histogram->GetXaxis()->GetBinWidth(ibin);
    double data = histogram->GetBinContent(ibin);
    double error = histogram->GetBinError(ibin);
    if(error == 0.) continue; // Avoid division by zero
    double center = histogram->GetBinCenter(ibin);
    double phasespace = center*center*4*M_PI;
    double theor = LevyAvg1DFunc(&x, params)*binwidth*integral*phasespace;
    double chi = (data-theor)/error;
    chi2 += chi*chi;
    NDF++;
  }
  NDF -= 5;
  return chi2;
}

int main(int argc, char** argv)
{
// Initialize Levy reader object
  myLevy_reader = new Levy_reader("levy_proj3D_values.dat"); // Download this file from https://csanad.web.elte.hu/phys/levy_proj3D_values.dat

//files directory 
  //if the out directory not exits, create it
  if (gSystem->AccessPathName(outDir)) { // 检查路径是否存在:ml-citation{ref="3" data="citationList"}
    if (gSystem->mkdir(outDir, kTRUE) == -1) {
      Error("SavePDF", "目录创建失败: %s (错误码: %d)", outDir.Data(), TSystem::GetErrno());
      return -1;
    }
  }


//for all events in all files
    int centbinNameId=0;
    char ktName[kKtBin][25];
    for(int i=0;i<kKtBin;i++) sprintf(ktName[i],"%.3f-%.3f",ktbd[i],ktbd[i+1]);
    //(alpha, R) 2D histograms for all events
    TH2D* hR_alpha[kKtBin];
      for(Int_t jIM=0; jIM<kKtBin; jIM++){
      TString hNameR_A = Form("hR_#alpha_kT%d",jIM);
      TString hTitleR_A = Form("%s, k_{T} %s GeV ;  #alpha; R [fm]",centName[centbinNameId], ktName[jIM]);//R vs alpha
      hR_alpha[jIM] = new TH2D(hNameR_A, hTitleR_A, 100, 1.0, 2.0, 200, 1.0, 15);
    }
    //histograms for all events
    TH1D *hbim = new TH1D("hbim", "impact parameter", 100, 0, 20);
    double bim = -1;
    int nEvtsTotal = 0;


  for(int fi=1; fi<argc;++fi){
    int fileID = std::atoi(argv[fi]);
    //root files initialization
    std::vector<std::string> root_files;
    for(int i = 0; i <EvtNum; ++i) {
      root_files.push_back(Dir + "out_histos/D_rho_" + std::to_string(fileID) + "_" + std::to_string(i) + ".root");
    }
  //  outDir = Form("%s/%d", outDir.Data(), fileID);

  //centrality bin
    int centbin = 0;

    TString infilename = Form("%s/kTMean/kTBin_results_%d.txt", Dir.c_str(), fileID);
    std::ifstream infileInfo(infilename);

  // Iterating through the histograms and perform the fitting on all of them
    for (int iEvt = 0; iEvt < EvtNum; iEvt++) {
      cout<<"============================================================================================================="<<endl;
      cout<<"======================================"<<" Proceeding Evt: "<<iEvt<<"====================================================="<<endl;
      cout<<"============================================================================================================="<<endl;
      cout<<"-------------------------------------------------------------------------------------------------------------"<<endl;
      cout<<" Proceeding: "<<root_files[iEvt]<<endl;
      cout<<"-------------------------------------------------------------------------------------------------------------"<<endl;
      // Obtain histograms from data file
      //TFile* infile = new TFile("D_rho_0.root"); // An example file
      TFile *infile = new TFile(root_files[iEvt].c_str(), "READ");
      if (!infile || infile->IsZombie()) {
        std::cerr << "Error: Failed to open the file: " << root_files[iEvt] << std::endl;
        delete infile;
        continue;
      }



    //read from outfile ktBin_results from RhoDis.C
      //-------------------read from infile Start---------------------
      std::vector<EventInfo> EvtInfo;
      if (!infileInfo.is_open()) {
       std::cerr << "文件打开失败: " << strerror(errno) << std::endl; // 输出系统错误信息
      } 
      if (GetEventInfo(infileInfo, iEvt, EvtInfo)) {
        cout<<"-------info read from file: -------"<<endl;
        // for(const auto& evt : EvtInfo){
        //for(Int_t jIM=0; jIM<kKtBin; jIM++){
        const auto& evt = EvtInfo[0];
        cout<<"eventIndex: "<< evt.evtInd<<", bim = "<< evt.bim<<", centbin = "<< evt.centBin<<", ktbin: "<<
        evt.ktbin<<", ktmean = "<< evt.ktmean<<", kterror = "<< evt.kterror<<", npairs = "<< evt.nPairs<<endl;
        centbin = evt.centBin;
        bim = evt.bim;
        EvtInfo.clear();
      }
      //-------------------read from infile Start---------------------


      hbim->Fill(bim);

    //output pdf to store all the fits
      TString pdfFileName = TString(Form("%s/1D_Fits_%d_%d.pdf",outDir.Data(),fileID,iEvt));
    //output pdf to store the 2D (alpha,Rout...) 
      //TString pdfNameAlpha_R = TString(Form("%s/Alpha_R_1D_%d_Events.pdf",outDir.Data(), EvtNum));
    // Create canvas for plotting
      TCanvas *c1 = new TCanvas("c1", "", 700, 500);
      c1->Print(pdfFileName + "[");  

    //---------------loop for different kt bins--------------------
      for(Int_t jIM=0; jIM<kKtBin; jIM++){
        //  cout<<"==========================Processing kT bin："<<jIM<<"===================="<<endl;
        //the histo names for different kt bins
        TString hName("hDrho_");
        TString hNameRho = hName + "Evt" + Form("%d",iEvt) + "Cent" + Form("%d",centbin) + "kt" + Form("%d",jIM);
        histogram = (TH1D*)infile->Get(hNameRho);
        cout<<hNameRho<<endl;

      // Create the minimizer
        ROOT::Math::Minimizer* minimizer = ROOT::Math::Factory::CreateMinimizer("Minuit2", "Migrad");
      // Set the minimizer properties
        minimizer->SetMaxFunctionCalls(10000);//10000
        minimizer->SetMaxIterations(10000);//10000
        minimizer->SetTolerance(0.001);
      // Create the function to be minimized
        ROOT::Math::Functor functor(&myChi2, NPAR);
        minimizer->SetFunction(functor);
      // Set the initial parameters and their steps
        minimizer->SetLimitedVariable(0, "alpha", 1.1, 0.01, 0.5, 2.0);
        minimizer->SetLimitedVariable(1, "R", 8.0, 0.01, 2.0, 12.0);
        minimizer->SetLimitedVariable(2, "N", 1.0 ,0.01, 0.0, 2.0);
        //minimizer->SetVariable(2, "N", 1., 0.01);
      // Minimize the function
        minimizer->Minimize();
        minimizer->PrintResults();

      // Save the results
        const double *params = minimizer->X();
        const double *errors = minimizer->Errors();
        const double chi2val = minimizer->MinValue();
        double CL = TMath::Prob(chi2val, NDF);
        cerr << "chi^2/NDF = " << chi2val << "/" << NDF << " -> C.L. = " << CL << endl;

      // ROOT functions for drawing the fit
        TF1* f_levy_func_fitted;
        TF1* f_levy_func_fullrange;

      // Rescale histogram for plotting
        double integral = histogram->Integral();
        cout<<"integral: "<<integral<<endl;
        for (int ibin = 1; ibin <= histogram->GetNbinsX(); ibin++)
        {
        double content = histogram->GetBinContent(ibin);
        double error = histogram->GetBinError(ibin);
        double binwidth = histogram->GetXaxis()->GetBinWidth(ibin);
        double center = histogram->GetBinCenter(ibin);
        double phasespace = center*center*4*M_PI;
        histogram->SetBinContent(ibin, content / binwidth / phasespace);
        histogram->SetBinError(ibin, error / binwidth / phasespace);
        }
        histogram->Scale(1.0 / integral);

      //Draw the histogram with fit
        c1->cd();
        gPad->SetLogx();
        gPad->SetLogy();
        // Set histogram plotting properties and draw it
        histogram->SetTitle("");
        histogram->GetXaxis()->SetTitle("|#rho_{LCMS}|");
        histogram->GetYaxis()->SetTitle("D(#rho_{LCMS})");
        histogram->GetYaxis()->SetTitleOffset(1.5);
        histogram->SetStats(0);
        //histogram->GetYaxis()->SetRangeUser(1e-10, 1e-3);
        //histogram->GetXaxis()->SetRangeUser(0.1, 200.);
        histogram->GetYaxis()->SetRangeUser(5e-13, 1e-2);
        histogram->GetXaxis()->SetRangeUser(0.1, 1000.);
        histogram->SetMarkerColor(kBlue);
        histogram->SetMarkerSize(1);
        histogram->SetMarkerStyle(8);
        histogram->SetLineColor(kBlue);
        histogram->GetYaxis()->SetTitleSize(0.04);
        histogram->GetXaxis()->SetTitleSize(0.04);
        histogram->Draw("pe");

      // Create a new function with the fitted parameters
        f_levy_func_fitted = new TF1("f_levy_func_fitted", LevyAvg1DFunc, fit_min, fit_max, NPAR);
        f_levy_func_fitted->SetParameters(params[0], params[1], params[2]); // alpha, R, N
        f_levy_func_fitted->SetLineStyle(1); 
        f_levy_func_fitted->SetLineWidth(4);
        f_levy_func_fitted->SetLineColor(kRed);
        f_levy_func_fitted->Draw("same");
      // Another function to be drawin in the full range
        f_levy_func_fullrange = new TF1("f_levy_func_fullrange", LevyAvg1DFunc, 0.1, 200., NPAR);
        f_levy_func_fullrange->SetParameters(params[0], params[1], params[2]); // alpha, R, N
        f_levy_func_fullrange->SetLineStyle(2);
        f_levy_func_fullrange->SetLineWidth(4);
        f_levy_func_fullrange->SetLineColor(kRed);
        f_levy_func_fullrange->Draw("same");

      // Draw parameters on the plot
        TLatex l;
        l.SetNDC();
        l.SetTextSize(0.035);
        l.DrawLatex(0.2,0.55,  Form(" k_{T} %s GeV", ktName[jIM]));
        l.DrawLatex(0.2,0.5,  Form("#alpha = %.2f #pm %.2f",params[0],errors[0]));
        l.DrawLatex(0.2,0.45, Form("R = (%.2f #pm %.2f) fm",params[1], errors[1]));
        l.DrawLatex(0.2,0.40, Form("#chi^{2} / NDF = %.2f / %d",chi2val,NDF));
        l.DrawLatex(0.2,0.35, Form("C.L.: %.2f%%",CL * 100));

      //2D (alpha, Rout) Fill
        hR_alpha[jIM]->Fill(params[0], params[1]);
        f_levy_func_fitted->SetBit(kCanDelete);
        f_levy_func_fullrange->SetBit(kCanDelete);
        c1->Print(pdfFileName);  
      }//loop for different kT bins

      c1->Print(pdfFileName + "]");  
      delete infile;
      delete c1;
    }//for all events
    nEvtsTotal += EvtNum;
  }//for all files in the list

//2D R_Alpha[kKTBin] histograms for all events
  const int kCansPerPage = 4; // 每页显示的直方图数量
  TCanvas *cra = new TCanvas("cra", "R vs #alpha", 1200, 1600);
  TString pdf_R_alpha_2D = TString(Form("%s/R_alpha_%dEvents.pdf",outDir.Data(),nEvtsTotal));
  int totalPages = (kKtBin + kCansPerPage - 1) / kCansPerPage;
  totalPages++;//first page for bim
  cout<<"totalPages: "<<totalPages<<endl;
  for (int iPage = 0; iPage < totalPages; ++iPage) {
    cra->Clear();
    if(iPage ==0){cra->cd(); hbim->Draw();}
    else{
      cra->Divide(2, 2);
      for (int iSub = 0; iSub < kCansPerPage; ++iSub) {
        int iHist = (iPage-1) * kCansPerPage + iSub;//the first page is bim, iPage->iPage-1
        if (iHist >= kKtBin) break; 
        cra->cd(iSub + 1);      
        hR_alpha[iHist]->Draw("colz");     
      }
    }
    cout<<"-----Page is: "<<iPage<<"-------"<<endl;   
    if (iPage == 0) {cra->SaveAs(pdf_R_alpha_2D + "(");} 
    else if (iPage == totalPages-1) { cra->SaveAs(pdf_R_alpha_2D + ")");} // end pdf writing} 
    else {cra->SaveAs(pdf_R_alpha_2D);}
  }

  delete cra;

  TFile *outputRoot = new TFile(Form("%s/Alpha_R_mT_1D_%dEvts.root",outDir.Data(), nEvtsTotal), "RECREATE");
  TGraphErrors *graph_kT_R;
  TGraphErrors *graph_kT_alpha;
  TCanvas *Canvas_R_alpha = new TCanvas("R_alpha", "R and #alpha vs m_{T}", 1200, 1600);
  TString pdf_R_alpha = TString(Form("%s/R_alpha_mT_1D_%dEvts.pdf",outDir.Data(), nEvtsTotal));

//Get the mean of aplha and R from the 2D (alpha,R) histograms of all events
  double mean_alpha[kKtBin], stdev_alpha[kKtBin], mean_R[kKtBin], stdev_R[kKtBin];
  TH1D* h_alpha_proj[kKtBin];
  TH1D* h_R_proj[kKtBin];
  for (int ki=0;ki<kKtBin;ki++){
    //projection of 2D(alpha, R)
    h_alpha_proj[ki] = hR_alpha[ki]->ProjectionX("h_alpha_proj");
    h_R_proj[ki] = hR_alpha[ki]->ProjectionY("h_R_proj");
    //get the mean and error for alpha and R
    mean_alpha[ki] = h_alpha_proj[ki]->GetMean();
    stdev_alpha[ki] = h_alpha_proj[ki]->GetStdDev();
    mean_R[ki] = h_R_proj[ki]->GetMean();
    stdev_R[ki] = h_R_proj[ki]->GetStdDev();
    h_alpha_proj[ki]->Write();
    h_R_proj[ki]->Write();
    // delete h_alpha_proj[ki];
    // delete h_R_proj[ki];
  }

//Read mT mean and error
  kTMTData data = ReadkTandMTValues(Dir,kKtBin);

//For all events, draw the R and alpha vs kTMean
  Canvas_R_alpha->Clear();
  Canvas_R_alpha->Divide(1,2);
  //R vs kT
  Canvas_R_alpha->cd(1);
  graph_kT_R = new TGraphErrors(kKtBin, data.mTMean.data(), mean_R, data.mTError.data(), stdev_R);//mT
  graph_kT_R->SetName("graph_kT_R");
  //graph_kT_R = new TGraphErrors(kKtBin, kTMean, mean_R,kTError, RErr);//running only one event
  graph_kT_R->SetTitle(Form("%s, R vs <m_{T}>;<m_{T}> [GeV/c];R [fm]", centName[centbinNameId])); 
  //graph_kT_R->SetTitle(Form("%s, R vs <m_{T}>;<m_{T}> [GeV/c];R [fm]", centNameMerged[centbin])); 
  graph_kT_R->SetMarkerStyle(20);   
  graph_kT_R->SetMarkerColor(kBlue); 
  graph_kT_R->SetFillColor(kBlue-10);
  graph_kT_R->SetFillStyle(3001);   
  graph_kT_R->SetLineColor(kRed); 
  graph_kT_R->Draw("APE3");  
  //graph_kT_R->GetXaxis()->SetRangeUser(0.1, 0.8);//X Range compared to EPOS3 drawing
  graph_kT_R->GetXaxis()->SetLimits(0.1, 0.8); 
  graph_kT_R->GetYaxis()->SetRangeUser(3.5, 11);//Y Range compared to EPOS3 drawing
  //alpha vs kT
  Canvas_R_alpha->cd(2);
  graph_kT_alpha = new TGraphErrors(kKtBin, data.mTMean.data(), mean_alpha, data.mTMean.data(), stdev_alpha);//mT
  graph_kT_alpha->SetName("graph_kT_alpha");
  //graph_kT_alpha = new TGraphErrors(kKtBin, kTMean, mean_alpha,kTError, AlphaErr);//runing only one event
  graph_kT_alpha->SetTitle(Form("%s, #alpha vs <m_{T}>;<m_{T}> [GeV/c];#alpha",centName[centbinNameId])); // 标题和坐标轴标签
  //graph_kT_alpha->SetTitle(Form("%s, #alpha vs <m_{T}>;<m_{T}> [GeV/c];#alpha",centNameMerged[centbin])); // 标题和坐标轴标签
  graph_kT_alpha->SetMarkerStyle(20);   
  graph_kT_alpha->SetMarkerColor(kRed); 
  graph_kT_alpha->SetFillColor(kRed-10);
  graph_kT_alpha->SetFillStyle(3001);
  graph_kT_alpha->SetLineColor(kBlue); 
  graph_kT_alpha->Draw("APE3");  
  graph_kT_alpha->GetXaxis()->SetLimits(0.1, 0.8);   // X compared with EPOS3 drawing
  // graph_kT_alpha->SetMinimum(0.9);                   // Y
  //graph_kT_alpha->SetMaximum(2.2); 
  graph_kT_alpha->GetYaxis()->SetRangeUser(0.9, 2.2);
  Canvas_R_alpha->SaveAs(pdf_R_alpha);
  Canvas_R_alpha->SaveAs("R_alpha_mT.png");
  // delete Canvas_R_alpha;
  Canvas_R_alpha->Update();
  //Canvas_R_alpha->WaitPrimitive();
  cout<<"R and #alpha vs mT drawed for all events "<<endl;

  //save the grs to output root file
  graph_kT_R->Write();
  graph_kT_alpha->Write();
  for(Int_t jIM=0; jIM<kKtBin; jIM++){
    hR_alpha[jIM]->Write();
    //h_alpha_proj[jIM]->Write();
    //h_R_proj[jIM]->Write();
    // delete hR_alpha[jIM];
    //delete h_alpha_proj[jIM];
    //delete h_R_proj[jIM];
  }
  outputRoot->Close();
  delete Canvas_R_alpha;
  return 0;
}
