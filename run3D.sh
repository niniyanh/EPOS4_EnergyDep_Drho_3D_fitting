#!/bin/bash

#ROOT_SCRIPT="RhoDis.C"
#DATA_DIR="/project/femtoscopy/data/EPOS3_AuAu_200GeV"

#ECM_LIST=("7.7" "9.2" "11.5" "14.5" "19.6" "27" "62.4" "130" "200") 
ECM_LIST=("7.7") 
#ECM_LIST=("7.7" "9.2" "11.5" "14.5") 
#DATA_DIR="/project/femtoscopy/data/EPOS3_AuAu_200GeV"
EvtNum=4
for Ecm in "${ECM_LIST[@]}"; do
    LIST_FILE="/users/huang/EPOS4_Analysis/AuAu_x3ff/RhoDis/${Ecm}_test.dat"
	if [[ ! -f "$LIST_FILE" ]]; then
		echo "List file not found: $LIST_FILE"
		continue
	fi

	ids=()
	while read -r file_name; do
	  #  echo "▶ Processing file: $full_path"
	    file_id=$(echo "$file_name" | grep -oP '\d+(?=\.root$)')
	    ids+=("$file_id")
	    #break; #only the first one
	done < "$LIST_FILE"
	./levy_proj3D_fit.exe "$EvtNum" "$Ecm" "${ids[@]}"
done



