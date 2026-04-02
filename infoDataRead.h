#ifndef INFOREAD_H
#define INFOREAD_H

#include "my_includes.h"

	const int NDIR = 3;
	const int kKtBin = 17;

// ---- kT and mT ----
//read kTMean and calculate mTMean
    struct kTMTData {
      std::vector<double> kTMean;
      std::vector<double> kTError;
      std::vector<double> mTMean;
      std::vector<double> mTError;
      kTMTData(size_t size):
      kTMean(size), kTError(size), mTMean(size), mTError(size) {}
    };

    kTMTData ReadkTandMTValues(const std::string& Dir, int size);


    //Read alpha and Rout... mean and error, from 2D histograms projections
    struct AlphaRStats {
      std::vector<std::vector<double>> mean_alpha;
      std::vector<std::vector<double>> stdev_alpha;
      std::vector<std::vector<double>> mean_R;
      std::vector<std::vector<double>> stdev_R;
      AlphaRStats(size_t NDIR, size_t kKtBin)
      : mean_alpha(NDIR, std::vector<double>(kKtBin)),
      stdev_alpha(NDIR, std::vector<double>(kKtBin)),
      mean_R(NDIR, std::vector<double>(kKtBin)),
      stdev_R(NDIR, std::vector<double>(kKtBin))
      {}
    };

	AlphaRStats ComputeAlphaRStats(TH2D* hR_alpha[NDIR][kKtBin], int NDIR, int kKtBin);


    //Read the general information for a single event
    struct EventInfo {
      int evtInd;
      float bim;
      int centBin;
      int ktbin;
      float ktmean;
      float kterror;
      int nPairs;
    };

    bool GetEventInfo(std::ifstream& infileInfo, int targetEventIndex, std::vector<EventInfo>& outEventInfo);


#endif // INFOREAD_H
