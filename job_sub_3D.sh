#!/bin/bash

#ECM_LIST=("7.7" "9.2" "11.5" "14.5" "19.6" "27.0" "62.4" "130.0" "200.0") 
#ECM_LIST=("27.0" "130.0" "200.0")  # 可扩展为多个，例如 ("7.7" "9.2" "11.5")
ECM_LIST=("7.7")  # 可扩展为多个，例如 ("7.7" "9.2" "11.5")
JOBS_DIR="jobs"
TEMPLATE="run3D_temp.sh"
FILES_PER_JOB=10  # 每个任务处理的文件数

mkdir -p "$JOBS_DIR"
rm -f "$JOBS_DIR"/chunk_* "$JOBS_DIR"/startscript*.sh "$JOBS_DIR"/slurm-*.out

for Ecm in "${ECM_LIST[@]}"; do
    LIST_FILE="/users/huang/EPOS4_Analysis/AuAu_x3ff/RhoDis/${Ecm}_list.dat"
    
    if [[ ! -f "$LIST_FILE" ]]; then
        echo "List file not found: $LIST_FILE"
        continue
    fi

    # 提取 file ID 到临时 ID 文件
    ID_LIST_FILE="$JOBS_DIR/${Ecm}_ids.txt"
    > "$ID_LIST_FILE"  # 清空/创建文件

    while read -r file_name; do
        file_id=$(echo "$file_name" | grep -oP '\d+(?=\.root$)')
        [[ -n "$file_id" ]] && echo "$file_id" >> "$ID_LIST_FILE"
    done < "$LIST_FILE"

    # 拆分为多个 chunk，每个包含 $FILES_PER_JOB 行
    split -l $FILES_PER_JOB -d "$ID_LIST_FILE" "$JOBS_DIR/chunk_${Ecm}_"

    # 遍历所有 chunk，生成并提交脚本
    chunks=($JOBS_DIR/chunk_${Ecm}_*)
    count=0

    for chunk_file in "${chunks[@]}"; do
        script_name=$(printf "startscript_%s_%02d.sh" "$Ecm" "$count")
        script_path="$JOBS_DIR/$script_name"

        # 替换模板中的占位符（ECM 和 chunk 文件路径）
        sed -e "s|__CHUNK_NAME__|$chunk_file|" \
            -e "s|__ECM__|$Ecm|" "$TEMPLATE" > "$script_path"

        chmod +x "$script_path"

        echo "▶ Submitting $script_path ..."
        sbatch -p hpc2019 -n 1 -o "$JOBS_DIR/slurm-%j.out" "$script_path"

        ((count++))
    done
done

