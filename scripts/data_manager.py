#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
数据管理和验证工具

功能：
1. 验证 CSV 数据格式
2. 数据质量检查
3. 数据统计信息
4. 数据合并和分割

使用示例：
python data_manager.py --validate ../data/ticks.csv
python data_manager.py --stats ../data/ticks.csv
python data_manager.py --merge ../data/*.csv --output ../data/merged.csv
"""

import pandas as pd
import argparse
import os
import glob
from datetime import datetime


def validate_csv(csv_file):
    """
    验证 CSV 数据格式
    """
    print(f"验证文件: {csv_file}")

    try:
        df = pd.read_csv(csv_file)

        # 检查必需的列
        required_columns = [
            'symbol', 'timestamp', 'last_price', 'volume', 'turnover',
            'bid1_price', 'bid1_volume', 'ask1_price', 'ask1_volume',
            'open', 'high', 'low', 'pre_close', 'upper_limit', 'lower_limit'
        ]

        missing_columns = [col for col in required_columns if col not in df.columns]

        if missing_columns:
            print(f"❌ 错误：缺少列: {', '.join(missing_columns)}")
            return False

        print(f"✅ 列格式正确")

        # 检查数据类型
        errors = []

        # 检查价格字段（应该是整数）
        price_columns = ['last_price', 'bid1_price', 'ask1_price', 'open',
                        'high', 'low', 'pre_close', 'upper_limit', 'lower_limit']
        for col in price_columns:
            if not pd.api.types.is_integer_dtype(df[col]):
                errors.append(f"{col} 应该是整数类型")

        # 检查成交量（应该是整数）
        volume_columns = ['volume', 'bid1_volume', 'ask1_volume', 'turnover']
        for col in volume_columns:
            if not pd.api.types.is_integer_dtype(df[col]):
                errors.append(f"{col} 应该是整数类型")

        if errors:
            print(f"❌ 数据类型错误:")
            for error in errors:
                print(f"   - {error}")
            return False

        print(f"✅ 数据类型正确")

        # 检查时间戳格式
        try:
            pd.to_datetime(df['timestamp'])
            print(f"✅ 时间戳格式正确")
        except:
            print(f"❌ 时间戳格式错误")
            return False

        # 检查数据完整性
        null_counts = df.isnull().sum()
        if null_counts.sum() > 0:
            print(f"⚠️  警告：存在空值:")
            for col, count in null_counts[null_counts > 0].items():
                print(f"   - {col}: {count} 个空值")
        else:
            print(f"✅ 无空值")

        # 检查价格合理性
        if (df['last_price'] <= 0).any():
            print(f"❌ 错误：存在非正价格")
            return False

        if (df['high'] < df['low']).any():
            print(f"❌ 错误：最高价小于最低价")
            return False

        print(f"✅ 价格数据合理")

        print(f"\n✅ 验证通过！")
        return True

    except Exception as e:
        print(f"❌ 验证失败: {e}")
        return False


def show_stats(csv_file):
    """
    显示数据统计信息
    """
    print(f"统计信息: {csv_file}")
    print("=" * 60)

    try:
        df = pd.read_csv(csv_file)

        # 基本信息
        print(f"总行数: {len(df)}")
        print(f"文件大小: {os.path.getsize(csv_file) / 1024 / 1024:.2f} MB")

        # 股票信息
        symbols = df['symbol'].unique()
        print(f"\n股票数量: {len(symbols)}")
        print(f"股票代码: {', '.join(symbols)}")

        # 时间范围
        df['timestamp'] = pd.to_datetime(df['timestamp'])
        print(f"\n时间范围:")
        print(f"  开始: {df['timestamp'].min()}")
        print(f"  结束: {df['timestamp'].max()}")
        print(f"  跨度: {(df['timestamp'].max() - df['timestamp'].min()).days} 天")

        # 每个股票的数据量
        print(f"\n各股票数据量:")
        for symbol in symbols:
            count = len(df[df['symbol'] == symbol])
            print(f"  {symbol}: {count} 条")

        # 价格统计
        print(f"\n价格统计（元）:")
        print(f"  最低价: {df['last_price'].min() / 100:.2f}")
        print(f"  最高价: {df['last_price'].max() / 100:.2f}")
        print(f"  平均价: {df['last_price'].mean() / 100:.2f}")

        # 成交量统计
        print(f"\n成交量统计:")
        print(f"  最小: {df['volume'].min():,}")
        print(f"  最大: {df['volume'].max():,}")
        print(f"  平均: {df['volume'].mean():,.0f}")

        print("=" * 60)

    except Exception as e:
        print(f"错误: {e}")


def merge_csv_files(input_files, output_file):
    """
    合并多个 CSV 文件
    """
    print(f"合并 {len(input_files)} 个文件...")

    try:
        dfs = []
        for file in input_files:
            print(f"  读取: {file}")
            df = pd.read_csv(file)
            dfs.append(df)

        # 合并
        merged_df = pd.concat(dfs, ignore_index=True)

        # 按时间戳排序
        merged_df['timestamp'] = pd.to_datetime(merged_df['timestamp'])
        merged_df = merged_df.sort_values('timestamp')
        merged_df['timestamp'] = merged_df['timestamp'].dt.strftime('%Y-%m-%d %H:%M:%S')

        # 去重
        before_count = len(merged_df)
        merged_df = merged_df.drop_duplicates(subset=['symbol', 'timestamp'])
        after_count = len(merged_df)

        if before_count > after_count:
            print(f"  去除重复: {before_count - after_count} 条")

        # 保存
        os.makedirs(os.path.dirname(output_file) if os.path.dirname(output_file) else '.', exist_ok=True)
        merged_df.to_csv(output_file, index=False)

        print(f"\n✅ 合并完成！")
        print(f"  总行数: {len(merged_df)}")
        print(f"  输出文件: {output_file}")

    except Exception as e:
        print(f"❌ 合并失败: {e}")


def split_by_symbol(csv_file, output_dir):
    """
    按股票代码分割文件
    """
    print(f"分割文件: {csv_file}")

    try:
        df = pd.read_csv(csv_file)
        symbols = df['symbol'].unique()

        os.makedirs(output_dir, exist_ok=True)

        for symbol in symbols:
            symbol_df = df[df['symbol'] == symbol]
            output_file = os.path.join(output_dir, f'{symbol.replace(".", "_")}.csv')
            symbol_df.to_csv(output_file, index=False)
            print(f"  {symbol}: {len(symbol_df)} 条 -> {output_file}")

        print(f"\n✅ 分割完成！")

    except Exception as e:
        print(f"❌ 分割失败: {e}")


def main():
    parser = argparse.ArgumentParser(description='数据管理和验证工具')
    parser.add_argument('--validate', metavar='FILE',
                       help='验证 CSV 文件格式')
    parser.add_argument('--stats', metavar='FILE',
                       help='显示数据统计信息')
    parser.add_argument('--merge', nargs='+', metavar='FILES',
                       help='合并多个 CSV 文件')
    parser.add_argument('--split', metavar='FILE',
                       help='按股票代码分割文件')
    parser.add_argument('--output', metavar='FILE',
                       help='输出文件路径')

    args = parser.parse_args()

    if args.validate:
        validate_csv(args.validate)

    elif args.stats:
        show_stats(args.stats)

    elif args.merge:
        if not args.output:
            print("错误：合并文件需要指定 --output")
            return
        merge_csv_files(args.merge, args.output)

    elif args.split:
        if not args.output:
            print("错误：分割文件需要指定 --output（输出目录）")
            return
        split_by_symbol(args.split, args.output)

    else:
        parser.print_help()


if __name__ == '__main__':
    main()
