    #include "infoDataRead.h"
    using namespace std;



// ---- kT and mT ----
    kTMTData ReadkTandMTValues(const std::string& Dir, int size)
    {
      kTMTData data(size);
      const double mass = 0.13957; // pion+
      int ikt;
      TString infilekTName = Form("%s/kTMean_1.txt", Dir.c_str());
      std::ifstream infilekT(infilekTName);
      if (!infilekT.is_open()) {
        std::cerr << "文件打开失败" << std::endl;
        return 1;
      }
      std::string linekT;
      while (std::getline(infilekT, linekT)){
        std::stringstream sss(linekT);
        std::cout << linekT << std::endl;
        if (linekT.find("kTBin") != std::string::npos) continue;
        sss >> ikt >> data.kTMean[ikt] >> data.kTError[ikt];
        data.mTMean[ikt] = sqrt(data.kTMean[ikt]*data.kTMean[ikt] + mass*mass);
        data.mTError[ikt] = (data.kTMean[ikt] / data.mTMean[ikt]) * data.kTError[ikt];
        //std::cout << "kTBin: " << ikt << ", Mean: " << kTMean[ikt] <<", Error: " << kTError[ikt]<<", mT Mean: " << mTMean[ikt] <<std::endl;
      }
      return data;
    }


// ---- Alpha and R ----

    AlphaRStats ComputeAlphaRStats(TH2D* hR_alpha[NDIR][kKtBin], int NDIR, int kKtBin) 
    {
      AlphaRStats stats(NDIR, kKtBin);
      for (int di = 0; di < NDIR; ++di){
        for (int kj = 0; kj < kKtBin; ++kj) {
      // 创建唯一名称防止重复
          TString projXName = Form("h_alpha_proj_dir%d_kt%d", di, kj);
          TString projYName = Form("h_R_proj_dir%d_kt%d", di, kj);
          TH1D* h_alpha_proj = hR_alpha[di][kj]->ProjectionX(projXName);
          TH1D* h_R_proj = hR_alpha[di][kj]->ProjectionY(projYName);
          stats.mean_alpha[di][kj] = h_alpha_proj->GetMean();
          stats.stdev_alpha[di][kj] = h_alpha_proj->GetStdDev();
          stats.mean_R[di][kj] = h_R_proj->GetMean();
          stats.stdev_R[di][kj] = h_R_proj->GetStdDev();
      // 可选写入
          if(di==0)  h_alpha_proj->Write();
          h_R_proj->Write();
      // 释放内存（如果不再使用）
          delete h_alpha_proj;
          delete h_R_proj;
        }//kT loop
      }//idir loop
      return stats;
    }




// ---- EventInfo ----
    
    bool GetEventInfo(std::ifstream& infileInfo, int targetEventIndex, std::vector<EventInfo>& outEventInfo) {
      std::string line;
      while (std::getline(infileInfo, line)) {
        cout<<"----------read a line:   "<<line<<endl;
        if (line.find("EventIndex") != std::string::npos || line.find("-----") != std::string::npos) continue;
        
        EventInfo evtInfo;
        size_t pos = line.find("-nan");
        if (pos != std::string::npos) {
            line.replace(pos, 4, "0.01");
            cout<<"line after replace"<<line<<endl;
        }
        std::istringstream iss(line);
        if (iss >> evtInfo.evtInd >> evtInfo.bim >> evtInfo.centBin >> evtInfo.ktbin >> evtInfo.ktmean >> evtInfo.kterror >> evtInfo.nPairs) {
          //std::cout<<"evtInfo.evtInd: "<<evtInfo.evtInd<<" targetEventIndex: "<<targetEventIndex<<std::endl;
          if (evtInfo.evtInd == targetEventIndex){
            //std::cout<<"target evt: "<<targetEventIndex<<std::endl;
            outEventInfo.push_back(evtInfo);
            // 添加后续 kKtBin - 1 行（无需再判断格式）
            for (int i = 1; i < kKtBin; ++i) {
              std::getline(infileInfo, line);
              std::istringstream iss2(line);
              EventInfo evtMore;
              iss2 >> evtMore.evtInd >> evtMore.bim >> evtMore.centBin >> evtMore.ktbin >> evtMore.ktmean >> evtMore.kterror >> evtMore.nPairs;
              outEventInfo.push_back(evtMore);
            }//ktBin -1 loop
              return true;
          }//target event
          return false;
        }//data line
        else {cout<<"iss read false"<<endl;}

      }//every line loop
      return false;
    }
