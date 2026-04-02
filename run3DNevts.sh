#!/bin/bash

# ECM_LIST=("7.7" "9.2" "11.5" "14.5" "19.6" "27" "62.4" "130" "200")
ECM_LIST=("200.0")
# ECM_LIST=("7.7" "9.2" "11.5" "14.5")
# DATA_DIR="/project/femtoscopy/data/EPOS3_AuAu_200GeV"

#Nevts_LIST=("20" "25" "30" "40" "45" "55" "60" "70" "80" "90" "100" "200")
#EvtNum_LIST=("10" "8" "6" "5" "4" "3" "3" "2" "2" "2" "2" "1" )

#Nevts_LIST=("100" "110" "120" "130" "150" "170" "190" "200")
#EvtNumFit_LIST=("2" "1" "1" "1" "1" "1" "1" "1" )

Nevts_LIST=("50")
EvtNumFit_LIST=("4")

for Ecm in "${ECM_LIST[@]}"; do
    LIST_FILE="/users/huang/EPOS4_Analysis/AuAu_x3ff/RhoDis/${Ecm}_list.dat"
    if [[ ! -f "$LIST_FILE" ]]; then
        echo "List file not found: $LIST_FILE"
        continue
    fi

   
    # 只取第一个文件
#    read -r first_file < "$LIST_FILE"
 #   file_id=$(echo "$first_file" | grep -oP '\d+(?=\.root$)')
  #  ids=("$file_id")

    ids=()
    read -r first_file < "$LIST_FILE"
  #  while read -r file_name; do
       file_id=$(echo "$first_file" | grep -oP '\d+(?=\.root$)')
       ids+=("$file_id")
    #done < "$LIST_FILE"

    for i in "${!EvtNumFit_LIST[@]}"; do
    	EvtNumFit="${EvtNumFit_LIST[$i]}"
    	Nevts="${Nevts_LIST[$i]}"
        echo "▶ Running levy_proj3D_fit.exe with Nevts=$Nevts, Ecm=$Ecm, IDs=${#ids[@]}"
        ./levy_proj3D_fit.exe "$Nevts" "$EvtNumFit" "$Ecm" "${ids[@]}"
    done
done




