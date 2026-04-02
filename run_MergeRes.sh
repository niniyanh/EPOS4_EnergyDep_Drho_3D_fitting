#!/bin/bash

# 定义能量列表
#ECM_LIST=("7.7" "9.2" "11.5" "14.5" "19.6" "27" "62.4" "130" "200")
ECM_LIST=("27.0" "130.0" "200.0")

# 循环运行 MergeResults.exe
for ecm in "${ECM_LIST[@]}"; do
    echo "▶ Running MergeResults.exe for √sNN = $ecm GeV"
    ./MergeResults.exe "$ecm"
    if [[ $? -ne 0 ]]; then
        echo "Failed for $ecm"
    else
        echo "Done for $ecm"
    fi
done

