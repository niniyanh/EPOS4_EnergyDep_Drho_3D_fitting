#!/bin/bash
# Example SLURM script template
# 请根据需要设置 SLURM 的资源请求

#module load gcc
#cd /your/working/directory

# 读取 chunk 文件中的每个 file ID，执行 fit 程序
#while read -r file_id; do
 #   echo "▶ Running fit for ECM=__ECM__, file ID=$file_id"
#    ./levy_proj3D_fit.exe __ECM__ "$file_id"
#done < __CHUNK_NAME__

# Read all file IDs from the chunk file into an array
mapfile -t ids < __CHUNK_NAME__

# Run the fit program with all IDs as arguments
./levy_proj3D_fit.exe __ECM__ "${ids[@]}"
