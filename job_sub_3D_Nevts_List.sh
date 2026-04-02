#!/bin/bash

#ECM_LIST=("7.7" "9.2" "11.5" "14.5" "19.6" "27.0" "39.0" "62.4" "130.0" "200.0")#All energies

#ECM_LIST=("200.0")
#ECM_LIST=("7.7" "19.6" "200.0")
ECM_LIST=("200.0")
#ECM_LIST=("9.2" "11.5" "14.5" "19.6" "27.0" "39.0" "62.4" "130.0" "200.0")
CONFIG_DIR="./configs"

NevtsPerJob=1  #  设置每个 job 包含的 Nevts 个数

TMP_DIR="jobs"
mkdir -p "$TMP_DIR"
mkdir -p logs


TARGET_NEVTS=(100)







for Ecm in "${ECM_LIST[@]}"; do
    config_file="${CONFIG_DIR}/${Ecm}.conf"
    if [[ ! -f "$config_file" ]]; then
        echo "❌ Config not found: $config_file"
        continue
    fi

    source "$config_file"
    #NEVTS_LIST=("10" "210" "310")
    # 根据 TARGET_NEVTS 过滤
    indices_to_run=()
    for target in "${TARGET_NEVTS[@]}"; do
        for ((k=0; k<${#Nevts_LIST[@]}; k++)); do
            if [[ "${Nevts_LIST[$k]}" -eq "$target" ]]; then
                indices_to_run+=($k)
            fi
        done
    done

    echo "▶ Only running Nevts = ${TARGET_NEVTS[*]}"

    #echo "→ Nevts_LIST size: ${#Nevts_LIST[@]}"

    LIST_DIR="/users/huang/EPOS4_Analysis/AuAu_x3ff/RhoDis/newlist"
    LIST_FILE="${LIST_DIR}/${Ecm}GeV_list.dat"
    if [[ ! -f "$LIST_FILE" ]]; then
        echo " List file not found: $LIST_FILE"
        continue
    fi

    # 只取第一个文件
    read -r first_file < "$LIST_FILE"
    file_id=$(echo "$first_file" | grep -oP '\d+(?=\.root$)')
    ids=("$file_id")

    echo "▶ ECM: $Ecm  |  Using file: $first_file → ID: $file_id"

    Ecm_tag=${Ecm//./_}



    job_count=0
    for ((i=0; i<${#indices_to_run[@]}; i+=NevtsPerJob)); do
        iJob=$((job_count++))

        # 取当前组的第一个和最后一个 Nevts
        firstNevts="${Nevts_LIST[${indices_to_run[$i]}]}"
        last_index=$((i + NevtsPerJob - 1))
        if [[ $last_index -ge ${#indices_to_run[@]} ]]; then
            last_index=$(( ${#indices_to_run[@]} - 1 ))
        fi
        lastNevts="${Nevts_LIST[${indices_to_run[$last_index]}]}"

        script_file="${TMP_DIR}/job_${Ecm_tag}_${iJob}_n${firstNevts}-${lastNevts}.sh"
        log_file="logs/log_${Ecm_tag}_${iJob}_n${firstNevts}-${lastNevts}.txt"


        cat > "$script_file" <<EOF
#!/bin/bash
#SBATCH --job-name=job_${Ecm_tag}_${iJob}_n${firstNevts}-${lastNevts}
#SBATCH --output=$log_file
#SBATCH --ntasks=1
#SBATCH --time=01:00:00

echo "▶ Starting job for √s = $Ecm"

EOF

        has_job=false
        for ((j=0; j<NevtsPerJob; j++)); do
            index=$((i + j))
            if [[ $index -lt ${#indices_to_run[@]} ]]; then
                idx="${indices_to_run[$index]}"
                Nevts="${Nevts_LIST[$idx]}"
                EvtNumFit="${EvtNumFit_LIST[$idx]}"

                if [[ "$Nevts" -eq 0 || "$EvtNumFit" -eq 0 ]]; then
                    #echo "Skip job: Nevts=$Nevts, EvtNumFit=$EvtNumFit"
                    echo "echo \" Skip: Nevts=$Nevts, EvtNumFit=$EvtNumFit\"" >> "$script_file"
                    continue
                fi
                                #if [[ "$Nevts" -eq 0 ]]; then continue; fi
                #if [[ "$Nevts" -eq 0 ]]; then echo "Skip NumEvts=0 at Nevts $Nevts"; continue; fi
                #EvtNumFit="${EvtNumFit_LIST[$index]}"
                echo "./levy_proj3D_fit.exe \"$Nevts\" \"$EvtNumFit\" \"$Ecm\" ${ids[*]}" >> "$script_file"
                has_job=true
                sleep 1
            fi
        done

        
        #chmod +x "$script_file"
        #sbatch "$script_file"
        #sbatch "$script_file" || echo "sbatch failed: $script_file"
        #sleep 0.2
        if $has_job; then
            chmod +x "$script_file"
            sbatch "$script_file" || echo "sbatch failed: $script_file"
        else
            echo "No valid Nevts in range $i-$((i+NevtsPerJob-1)), skipping job creation."
            rm -f "$script_file"
        fi
    done
done
