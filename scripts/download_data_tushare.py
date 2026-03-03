#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
A股历史数据下载工具（使用 Tushare）

Tushare 优势：
- 数据质量高，更新及时
- 支持更多数据类型（财务数据、指数等）
- 提供分钟级数据

注册获取 token：https://tushare.pro/register

依赖：
pip install tushare pandas

使用示例：
python download_data_tushare.py --token YOUR_TOKEN --symbols 600000.SH 000001.SZ --start 20240101 --end 20241231
"""

import tushare as ts
import pandas as pd
import argparse
import os
from datetime import datetime
import time


def init_tushare(token):
    """初始化 Tushare"""
    ts.set_token(token)
    return ts.pro_api()


def convert_symbol_to_tushare(symbol):
    """
    转换股票代码格式
    600000.SH -> 600000.SH (Tushare格式相同)
    000001.SZ -> 000001.SZ (Tushare格式相同)
    """
    return symbol


def download_minute_data_tushare(pro, symbol, start_date, end_date):
    """
    下载分钟级数据（Tushare）

    注意：分钟数据需要较高的积分权限
    """
    print(f"正在下载 {symbol} 的分钟数据...")

    try:
        # Tushare 分钟数据接口
        df = pro.stk_mins(
            ts_code=symbol,
            start_date=start_date,
            end_date=end_date,
            freq='1min'
        )

        if df is None or df.empty:
            print(f"警告：{symbol} 没有分钟数据（可能需要更高积分权限）")
            return None

        print(f"成功下载 {symbol} 的 {len(df)} 条分钟数据")
        return df

    except Exception as e:
        print(f"下载 {symbol} 分钟数据失败: {e}")
        print("提示：分钟数据需要较高的 Tushare 积分权限")
        return None


def download_daily_data_tushare(pro, symbol, start_date, end_date):
    """
    下载日线数据（Tushare）
    """
    print(f"正在下载 {symbol} 的日线数据...")

    try:
        # Tushare 日线数据接口
        df = pro.daily(
            ts_code=symbol,
            start_date=start_date,
            end_date=end_date
        )

        if df is None or df.empty:
            print(f"警告：{symbol} 没有日线数据")
            return None

        # 按日期排序
        df = df.sort_values('trade_date')

        print(f"成功下载 {symbol} 的 {len(df)} 条日线数据")
        return df

    except Exception as e:
        print(f"下载 {symbol} 日线数据失败: {e}")
        return None


def convert_tushare_daily_to_tick(df, symbol):
    """
    将 Tushare 日线数据转换为 Tick 格式
    """
    if df is None or df.empty:
        return None

    ticks = []

    for idx, row in df.iterrows():
        # 使用开盘时间 09:30:00
        timestamp = pd.to_datetime(row['trade_date']) + pd.Timedelta(hours=9, minutes=30)

        # 价格转换为分
        last_price = int(row['close'] * 100)
        open_price = int(row['open'] * 100)
        high_price = int(row['high'] * 100)
        low_price = int(row['low'] * 100)

        # 成交量（手）转换为股
        volume = int(row['vol'] * 100)
        # 成交额（千元）转换为分
        turnover = int(row['amount'] * 1000 * 100)

        # 昨收价
        if idx > 0:
            pre_close = int(df.iloc[idx-1]['close'] * 100)
        else:
            pre_close = int(row['pre_close'] * 100) if 'pre_close' in row else open_price

        # 涨跌停价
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


def save_to_csv(df, output_file):
    """保存为 CSV 文件"""
    os.makedirs(os.path.dirname(output_file) if os.path.dirname(output_file) else '.', exist_ok=True)
    df.to_csv(output_file, index=False)
    print(f"数据已保存到: {output_file}")


def main():
    parser = argparse.ArgumentParser(description='下载A股历史数据（Tushare）')
    parser.add_argument('--token', required=True,
                       help='Tushare token（在 https://tushare.pro 注册获取）')
    parser.add_argument('--symbols', nargs='+', required=True,
                       help='股票代码列表（如 600000.SH 000001.SZ）')
    parser.add_argument('--start', required=True,
                       help='开始日期（YYYYMMDD）')
    parser.add_argument('--end', required=True,
                       help='结束日期（YYYYMMDD）')
    parser.add_argument('--output', default='../data',
                       help='输出目录（默认：../data）')
    parser.add_argument('--type', choices=['minute', 'daily'], default='daily',
                       help='数据类型：minute（分钟）或 daily（日线），默认 daily')

    args = parser.parse_args()

    print("=" * 60)
    print("A股历史数据下载工具（Tushare）")
    print("=" * 60)
    print(f"股票代码: {', '.join(args.symbols)}")
    print(f"时间范围: {args.start} 至 {args.end}")
    print(f"数据类型: {args.type}")
    print(f"输出目录: {args.output}")
    print("=" * 60)

    # 初始化 Tushare
    try:
        pro = init_tushare(args.token)
        print("Tushare 初始化成功")
    except Exception as e:
        print(f"Tushare 初始化失败: {e}")
        print("请检查 token 是否正确")
        return

    all_ticks = []

    for symbol in args.symbols:
        print(f"\n处理 {symbol}...")

        # 下载数据
        if args.type == 'minute':
            df = download_minute_data_tushare(pro, symbol, args.start, args.end)
            # 分钟数据转换（需要实现）
            tick_df = None  # TODO: 实现分钟数据转换
        else:  # daily
            df = download_daily_data_tushare(pro, symbol, args.start, args.end)
            tick_df = convert_tushare_daily_to_tick(df, symbol)

        if tick_df is not None and not tick_df.empty:
            all_ticks.append(tick_df)

        # 避免请求过快（Tushare 有频率限制）
        time.sleep(0.5)

    if not all_ticks:
        print("\n错误：没有下载到任何数据")
        return

    # 合并所有数据
    combined_df = pd.concat(all_ticks, ignore_index=True)

    # 按时间戳排序
    combined_df = combined_df.sort_values('timestamp')

    # 生成输出文件名
    symbols_str = '_'.join([s.replace('.', '') for s in args.symbols])
    output_file = os.path.join(args.output, f'ticks_{symbols_str}_{args.start}_{args.end}.csv')

    # 保存
    save_to_csv(combined_df, output_file)

    print("\n" + "=" * 60)
    print("下载完成！")
    print(f"总共下载: {len(combined_df)} 条数据")
    print(f"输出文件: {output_file}")
    print("=" * 60)


if __name__ == '__main__':
    main()
