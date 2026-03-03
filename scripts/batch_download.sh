#!/bin/bash
# 批量下载历史数据脚本
# 使用方法: bash batch_download.sh

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DATA_DIR="$SCRIPT_DIR/../data"

echo "=========================================="
echo "批量下载A股历史数据"
echo "=========================================="

# 创建数据目录
mkdir -p "$DATA_DIR"

# 定义要下载的股票列表
SYMBOLS=(
    "600000.SH"  # 浦发银行
    "000001.SZ"  # 平安银行
    "600519.SH"  # 贵州茅台
    "000002.SZ"  # 万科A
    "600036.SH"  # 招商银行
)

# 时间范围
START_DATE="2024-01-01"
END_DATE="2024-12-31"

# 下载函数（带重试）
download_with_retry() {
    local symbol=$1
    local max_retries=3
    local retry_count=0

    while [ $retry_count -lt $max_retries ]; do
        echo "尝试下载 $symbol (第 $((retry_count + 1)) 次)..."

        if python download_data.py \
            --symbols "$symbol" \
            --start "$START_DATE" \
            --end "$END_DATE" \
            --type daily \
            --output "$DATA_DIR"; then
            echo "✅ $symbol 下载成功"
            return 0
        else
            retry_count=$((retry_count + 1))
            if [ $retry_count -lt $max_retries ]; then
                echo "⚠️  下载失败，等待 5 秒后重试..."
                sleep 5
            fi
        fi
    done

    echo "❌ $symbol 下载失败（已重试 $max_retries 次）"
    return 1
}

# 下载所有股票
success_count=0
fail_count=0

for symbol in "${SYMBOLS[@]}"; do
    echo ""
    echo "=========================================="
    echo "处理: $symbol"
    echo "=========================================="

    if download_with_retry "$symbol"; then
        success_count=$((success_count + 1))
    else
        fail_count=$((fail_count + 1))
    fi

    # 避免请求过快
    sleep 2
done

echo ""
echo "=========================================="
echo "下载完成"
echo "=========================================="
echo "成功: $success_count 只股票"
echo "失败: $fail_count 只股票"
echo "数据目录: $DATA_DIR"
echo "=========================================="

# 如果有成功下载的数据，合并它们
if [ $success_count -gt 0 ]; then
    echo ""
    echo "合并数据文件..."
    python data_manager.py \
        --merge "$DATA_DIR"/ticks_*_20240101_20241231.csv \
        --output "$DATA_DIR/merged_2024_all.csv" 2>/dev/null || true

    if [ -f "$DATA_DIR/merged_2024_all.csv" ]; then
        echo "✅ 数据已合并到: $DATA_DIR/merged_2024_all.csv"

        # 显示统计信息
        echo ""
        python data_manager.py --stats "$DATA_DIR/merged_2024_all.csv"
    fi
fi
