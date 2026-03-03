#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
A股历史数据下载工具（使用 AKShare）

功能：
1. 下载指定股票的历史分钟级数据
2. 转换为量化系统的 CSV 格式
3. 支持批量下载多只股票

依赖：
pip install akshare pandas

使用示例：
python download_data.py --symbols 600000.SH 000001.SZ --start 2024-01-01 --end 2024-12-31
"""

import akshare as ak
import pandas as pd
import argparse
import os
from datetime import datetime, timedelta
import time


def convert_symbol(symbol):
    """
    转换股票代码格式
    600000.SH -> sh600000 (AKShare格式)
    000001.SZ -> sz000001 (AKShare格式)
    """
    code, exchange = symbol.split('.')
    if exchange == 'SH':
        return f'sh{code}'
    elif exchange == 'SZ':
        return f'sz{code}'
    else:
        raise ValueError(f"Unknown exchange: {exchange}")


def download_minute_data(symbol, start_date, end_date):
    """
    下载分钟级数据

    Args:
        symbol: 股票代码（如 600000.SH）
        start_date: 开始日期（YYYY-MM-DD）
        end_date: 结束日期（YYYY-MM-DD）

    Returns:
        DataFrame: 分钟级数据
    """
    print(f"正在下载 {symbol} 的数据...")

    try:
        # 转换股票代码格式
        ak_symbol = convert_symbol(symbol)

        # 下载分钟数据（AKShare 提供1分钟K线）
        # 注意：免费接口可能有限制，建议分批下载
        df = ak.stock_zh_a_hist_min_em(
            symbol=ak_symbol,
            start_date=start_date.replace('-', ' '),
            end_date=end_date.replace('-', ' '),
            period='1',  # 1分钟
            adjust='qfq'  # 前复权
        )

        if df is None or df.empty:
            print(f"警告：{symbol} 没有数据")
            return None

        print(f"成功下载 {symbol} 的 {len(df)} 条数据")
        return df

    except Exception as e:
        print(f"下载 {symbol} 失败: {e}")
        return None


def convert_to_tick_format(df, symbol):
    """
    将 AKShare 的分钟K线数据转换为 Tick 格式

    Args:
        df: AKShare 返回的 DataFrame
        symbol: 股票代码（如 600000.SH）

    Returns:
        DataFrame: Tick 格式的数据
    """
    if df is None or df.empty:
        return None

    # AKShare 返回的列名：时间, 开盘, 收盘, 最高, 最低, 成交量, 成交额
    ticks = []

    for idx, row in df.iterrows():
        # 解析时间
        timestamp = pd.to_datetime(row['时间'])

        # 价格转换为分（整数）
        last_price = int(row['收盘'] * 100)
        open_price = int(row['开盘'] * 100)
        high_price = int(row['最高'] * 100)
        low_price = int(row['最低'] * 100)

        # 成交量和成交额
        volume = int(row['成交量'])
        turnover = int(row['成交额'] * 100)  # 转换为分

        # 计算昨收价（使用前一条数据的收盘价）
        if idx > 0:
            pre_close = int(df.iloc[idx-1]['收盘'] * 100)
        else:
            # 第一条数据，使用开盘价作为昨收价
            pre_close = open_price

        # 计算涨跌停价（A股普通股票 ±10%）
        upper_limit = int(pre_close * 1.10)
        lower_limit = int(pre_close * 0.90)

        # 模拟买卖盘口（使用收盘价 ±1分）
        bid1_price = last_price - 1
        ask1_price = last_price + 1
        bid1_volume = volume // 10  # 模拟买一量
        ask1_volume = volume // 10  # 模拟卖一量

        tick = {
            'symbol': symbol,
            'timestamp': timestamp.strftime('%Y-%m-%d %H:%M:%S'),
            'last_price': last_price,
            'volume': volume,
            'turnover': turnover,
            'bid1_price': bid1_price,
            'bid1_volume': bid1_volume,
            'ask1_price': ask1_price,
            'ask1_volume': ask1_volume,
            'open': open_price,
            'high': high_price,
            'low': low_price,
            'pre_close': pre_close,
            'upper_limit': upper_limit,
            'lower_limit': lower_limit
        }

        ticks.append(tick)

    return pd.DataFrame(ticks)


def save_to_csv(df, output_file):
    """
    保存为 CSV 文件

    Args:
        df: DataFrame
        output_file: 输出文件路径
    """
    # 确保输出目录存在
    os.makedirs(os.path.dirname(output_file) if os.path.dirname(output_file) else '.', exist_ok=True)

    # 保存为 CSV
    df.to_csv(output_file, index=False)
    print(f"数据已保存到: {output_file}")


def download_daily_data(symbol, start_date, end_date):
    """
    下载日线数据（备用方案，如果分钟数据不可用）

    Args:
        symbol: 股票代码（如 600000.SH）
        start_date: 开始日期
        end_date: 结束日期

    Returns:
        DataFrame: 日线数据
    """
    print(f"正在下载 {symbol} 的日线数据...")

    try:
        ak_symbol = convert_symbol(symbol)

        # 下载日线数据
        df = ak.stock_zh_a_hist(
            symbol=ak_symbol.replace('sh', '').replace('sz', ''),
            period='daily',
            start_date=start_date.replace('-', ''),
            end_date=end_date.replace('-', ''),
            adjust='qfq'
        )

        if df is None or df.empty:
            print(f"警告：{symbol} 没有日线数据")
            return None

        print(f"成功下载 {symbol} 的 {len(df)} 条日线数据")
        return df

    except Exception as e:
        print(f"下载 {symbol} 日线数据失败: {e}")
        return None


def convert_daily_to_tick(df, symbol):
    """
    将日线数据转换为 Tick 格式（每天生成一条开盘时的 Tick）
    """
    if df is None or df.empty:
        return None

    ticks = []

    for idx, row in df.iterrows():
        # 使用开盘时间 09:30:00
        timestamp = pd.to_datetime(row['日期']) + pd.Timedelta(hours=9, minutes=30)

        last_price = int(row['收盘'] * 100)
        open_price = int(row['开盘'] * 100)
        high_price = int(row['最高'] * 100)
        low_price = int(row['最低'] * 100)
        volume = int(row['成交量'])
        turnover = int(row['成交额'] * 100)

        # 昨收价
        if idx > 0:
            pre_close = int(df.iloc[idx-1]['收盘'] * 100)
        else:
            pre_close = open_price

        upper_limit = int(pre_close * 1.10)
        lower_limit = int(pre_close * 0.90)

        tick = {
            'symbol': symbol,
            'timestamp': timestamp.strftime('%Y-%m-%d %H:%M:%S'),
            'last_price': last_price,
            'volume': volume,
            'turnover': turnover,
            'bid1_price': last_price - 1,
            'bid1_volume': volume // 10,
            'ask1_price': last_price + 1,
            'ask1_volume': volume // 10,
            'open': open_price,
            'high': high_price,
            'low': low_price,
            'pre_close': pre_close,
            'upper_limit': upper_limit,
            'lower_limit': lower_limit
        }

        ticks.append(tick)

    return pd.DataFrame(ticks)


def main():
    parser = argparse.ArgumentParser(description='下载A股历史数据')
    parser.add_argument('--symbols', nargs='+', required=True,
                       help='股票代码列表（如 600000.SH 000001.SZ）')
    parser.add_argument('--start', required=True,
                       help='开始日期（YYYY-MM-DD）')
    parser.add_argument('--end', required=True,
                       help='结束日期（YYYY-MM-DD）')
    parser.add_argument('--output', default='../data',
                       help='输出目录（默认：../data）')
    parser.add_argument('--type', choices=['minute', 'daily'], default='daily',
                       help='数据类型：minute（分钟）或 daily（日线），默认 daily')

    args = parser.parse_args()

    print("=" * 60)
    print("A股历史数据下载工具")
    print("=" * 60)
    print(f"股票代码: {', '.join(args.symbols)}")
    print(f"时间范围: {args.start} 至 {args.end}")
    print(f"数据类型: {args.type}")
    print(f"输出目录: {args.output}")
    print("=" * 60)

    all_ticks = []

    for symbol in args.symbols:
        print(f"\n处理 {symbol}...")

        # 下载数据
        if args.type == 'minute':
            df = download_minute_data(symbol, args.start, args.end)
            tick_df = convert_to_tick_format(df, symbol)
        else:  # daily
            df = download_daily_data(symbol, args.start, args.end)
            tick_df = convert_daily_to_tick(df, symbol)

        if tick_df is not None and not tick_df.empty:
            all_ticks.append(tick_df)

        # 避免请求过快
        time.sleep(1)

    if not all_ticks:
        print("\n错误：没有下载到任何数据")
        return

    # 合并所有数据
    combined_df = pd.concat(all_ticks, ignore_index=True)

    # 按时间戳排序
    combined_df = combined_df.sort_values('timestamp')

    # 生成输出文件名
    start_str = args.start.replace('-', '')
    end_str = args.end.replace('-', '')
    symbols_str = '_'.join([s.replace('.', '') for s in args.symbols])
    output_file = os.path.join(args.output, f'ticks_{symbols_str}_{start_str}_{end_str}.csv')

    # 保存
    save_to_csv(combined_df, output_file)

    print("\n" + "=" * 60)
    print("下载完成！")
    print(f"总共下载: {len(combined_df)} 条数据")
    print(f"输出文件: {output_file}")
    print("=" * 60)


if __name__ == '__main__':
    main()
