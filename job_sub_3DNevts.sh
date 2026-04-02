#!/bin/bash

ECM_LIST=("200.0")
#Nevts_LIST=("100" "110" "120" "130" "150" "170" "190" "200")
#EvtNumFit_LIST=("2" "1" "1" "1" "1" "1" "1" "1")
CONFIG_DIR="./configs"

TMP_DIR="jobs"
mkdir -p "$TMP_DIR"
mkdir -p logs

for Ecm in "${ECM_LIST[@]}"; do
    config_file="${CONFIG_DIR}/${Ecm}.conf"
    source "$config_file" 
    LIST_FILE="/users/huang/EPOS4_Analysis/AuAu_x3ff/RhoDis/${Ecm}_list.dat"
    if [[ ! -f "$LIST_FILE" ]]; then
        echo "List file not found: $LIST_FILE"
        continue
    fi

    # 只读取第一行,for the fit when processing Merged Tchian 
    read -r first_file < "$LIST_FILE"

    # 提取 ID（假设 .root 前的数字就是 ID）
    file_id=$(echo "$first_file" | grep -oP '\d+(?=\.root$)')

    echo "Using file: $first_file"
    echo "Extracted ID: $file_id"

    # 如果还需要放进数组
    ids=("$file_id")


    #ids=()
    #while read -r file_name; do
     #   file_id=$(echo "$file_name" | grep -oP '\d+(?=\.root$)')
     #   ids+=("$file_id")
    #done < "$LIST_FILE"

    Ecm_tag=${Ecm//./_}
    total_jobs=$(( (${#Nevts_LIST[@]} + 1) / 2 ))

    for ((i=0; i<${#Nevts_LIST[@]}; i+=2)); do
        script_file="${TMP_DIR}/job_${Ecm_tag}_${i}.sh"
        log_file="logs/log_${Ecm_tag}_${i}.txt"

        cat > "$script_file" <<EOF
#!/bin/bash
#SBATCH --job-name=job_${Ecm_tag}_${i}
#SBATCH --output=$log_file
#SBATCH --ntasks=1
#SBATCH --time=01:00:00

cd "\$(dirname "\$0")/.."

echo "▶ Starting job for √s = $Ecm"

EOF

        # 加入两个 Nevts，每个写一行调用
        for j in 0 1; do
            index=$((i + j))
            if [[ $index -lt ${#Nevts_LIST[@]} ]]; then
                Nevts="${Nevts_LIST[$index]}"
                EvtNumFit="${EvtNumFit_LIST[$index]}"
                echo "./levy_proj3D_fit.exe \"$Nevts\" \"$EvtNumFit\" \"$Ecm\" ${ids[*]}" >> "$script_file"
            fi
        done

        chmod +x "$script_file"
        sbatch "$script_file"
    done
done
