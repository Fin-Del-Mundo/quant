#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
模拟历史数据生成工具

用于生成模拟的历史 Tick 数据，用于测试和演示
基于真实的价格波动模式生成数据

使用示例：
python generate_mock_data.py --symbols 600000.SH 000001.SZ --days 365 --output ../data/mock_2024.csv
"""

import pandas as pd
import numpy as np
import argparse
import os
from datetime import datetime, timedelta


def generate_trading_days(start_date, num_days):
    """
    生成交易日列表（排除周末）
    """
    trading_days = []
    current_date = start_date

    while len(trading_days) < num_days:
        # 排除周末
        if current_date.weekday() < 5:  # 0-4 是周一到周五
            trading_days.append(current_date)
        current_date += timedelta(days=1)

    return trading_days


def generate_price_series(initial_price, num_days, volatility=0.02):
    """
    生成价格序列（使用几何布朗运动）

    Args:
        initial_price: 初始价格（元）
        num_days: 天数
        volatility: 波动率（日波动率）

    Returns:
        价格序列（元）
    """
    # 生成随机收益率
    returns = np.random.normal(0, volatility, num_days)

    # 计算价格序列
    prices = [initial_price]
    for ret in returns:
        new_price = prices[-1] * (1 + ret)
        # 限制价格在合理范围内
        new_price = max(new_price, initial_price * 0.5)
        new_price = min(new_price, initial_price * 2.0)
        prices.append(new_price)

    return prices[1:]  # 去掉初始价格


def generate_intraday_ticks(date, open_price, close_price, high_price, low_price, volume):
    """
    生成日内多个 Tick（模拟分钟数据）

    Args:
        date: 日期
        open_price: 开盘价
        close_price: 收盘价
        high_price: 最高价
        low_p 最低价
        volume: 成交量

    Returns:
        Tick 列表
    """
    ticks = []

    # 生成交易时段的时间点
    # 上午：09:30 - 11:30 (120分钟)
    # 下午：13:00 - 15:00 (120分钟)
    morning_times = pd.date_range(
        start=date.replace(hour=9, minute=30),
        end=date.replace(hour=11, minute=30),
        freq='5min'  # 每5分钟一个 Tick
    )

    afternoon_times = pd.date_range(
        start=date.replace(hour=13, minute=0),
        end=date.replace(hour=15, minute=0),
        freq='5min'
    )

    all_times = list(morning_times) + list(afternoon_times)

    # 生成价格序列（从开盘价到收盘价）
    num_ticks = len(all_times)
    price_path = np.linspace(open_price, close_price, num_ticks)

    # 添加随机波动
    noise = np.random.normal(0, (high_price - low_price) * 0.1, num_ticks)
    price_path = price_path + noise

    # 确保价格在 high 和 low 之间
    price_path = np.clip(price_path, low_price, high_price)

    # 分配成交量
    volume_per_tick = volume // num_ticks

    for i, timestamp in enumerate(all_times):
        tick_price = int(price_path[i] * 100)  # 转换为分
        tick_volume = int(volume_per_tick * (1 + np.random.uniform(-0.3, 0.3)))

        ticks.append({
            'timestamp': timestamp,
            'last_price': tick_price,
            'volume': tick_volume,
            'open': int(open_price * 100),
            'high': int(high_price * 100),
            'low': int(low_price * 100),
        })

    return ticks


def generate_stock_data(symbol, start_date, num_days, initial_price, volatility=0.02):
    """
    生成单只股票的历史数据

    Args:
        symbol: 股票代码
        start_date: 开始日期
        num_days: 天数
        initial_price: 初始价格（元）
        volatility: 波动率

    Returns:
        DataFrame
    """
    print(f"生成 {symbol} 的数据...")

    # 生成交易日
    trading_days = generate_trading_days(start_date, num_days)

    # 生成价格序列
    close_prices = generate_price_series(initial_price, num_days, volatility)

    all_ticks = []

    for i, date in enumerate(trading_days):
        close_price = close_prices[i]

        # 生成开高低价
        open_price = close_price * (1 + np.random.uniform(-0.01, 0.01))
        high_price = max(open_price, close_price) * (1 + np.random.uniform(0, 0.02))
        low_price = min(open_price, close_price) * (1 - np.random.uniform(0, 0.02))

        # 生成成交量（随机）
        volume = int(np.random.uniform(300000, 1000000))

        # 计算昨收价
        if i > 0:
            pre_close = int(close_prices[i-1] * 100)
        else:
            pre_close = int(initial_price * 100)

        # 计算涨跌停价
        upper_limit = int(pre_close * 1.10)
        lower_limit = int(pre_close * 0.90)

        # 生成日内 Tick
        intraday_ticks = generate_intraday_ticks(
            date, open_price, close_price, high_price, low_price, volume
        )

        # 添加完整信息
        for tick in intraday_ticks:
            tick['symbol'] = symbol
            tick['turnover'] = tick['volume'] * tick['last_price']
            tick['bid1_price'] = tick['last_price'] - 1
            tick['bid1_volume'] = tick['volume'] // 10
            tick['ask1_price'] = tick['last_price'] + 1
            tick['ask1_volume'] = tick['volume'] // 10
            tick['pre_close'] = pre_close
            tick['upper_limit'] = upper_limit
            tick['lower_limit'] = lower_limit

            all_ticks.append(tick)

    df = pd.DataFrame(all_ticks)

    # 格式化时间戳
    df['timestamp'] = df['timestamp'].dt.strftime('%Y-%m-%d %H:%M:%S')

    # 重新排列列顺序
    df = df[[
        'symbol', 'timestamp', 'last_price', 'volume', 'turnover',
        'bid1_price', 'bid1_volume', 'ask1_price', 'ask1_volume',
        'open', 'high', 'low', 'pre_close', 'upper_limit', 'lower_limit'
    ]]

    print(f"  生成 {len(df)} 条 Tick 数据")

    return df


def main():
    parser = argparse.ArgumentParser(description='生成模拟历史数据')
    parser.add_argument('--symbols', nargs='+', required=True,
                       help='股票代码列表')
    parser.add_argument('--days', type=int, default=30,
                       help='交易日天数（默认30天）')
    parser.add_argument('--start', default='2024-01-01',
                       help='开始日期（YYYY-MM-DD）')
    parser.add_argument('--output', required=True,
                       help='输出文件路径')
    parser.add_argument('--volatility', type=float, default=0.02,
                       help='日波动率（默认0.02）')

    args = parser.parse_args()

    print("=" * 60)
    print("模拟历史数据生成工具")
    print("=" * 60)
    print(f"股票代码: {', '.join(args.symbols)}")
    print(f"交易日天数: {args.days}")
    print(f"开始日期: {args.start}")
    print(f"波动率: {args.volatility}")
    print(f"输出文件: {args.output}")
    print("=" * 60)

    # 解析开始日期
    start_date = datetime.strptime(args.start, '%Y-%m-%d')

    # 定义初始价格（可以根据实际情况调整）
    initial_prices = {
        '600000.SH': 9.50,   # 浦发银行
        '000001.SZ': 15.00,  # 平安银行
        '600519.SH': 1650.0, # 贵州茅台
        '000002.SZ': 8.50,   # 万科A
        '600036.SH': 38.0,   # 招商银行
    }

    all_data = []

    for symbol in args.symbols:
        initial_price = initial_prices.get(symbol, 10.0)
        df = generate_stock_data(
            symbol, start_date, args.days, initial_price, args.volatility
        )
        all_data.append(df)

    # 合并所有数据
    combined_df = pd.concat(all_data, ignore_index=True)

    # 按时间戳排序
    combined_df = combined_df.sort_values('timestamp')

    # 保存
    os.makedirs(os.path.dirname(args.output) if os.path.dirname(args.output) else '.', exist_ok=True)
    combined_df.to_csv(args.output, index=False)

    print("\n" + "=" * 60)
    print("生成完成！")
    print(f"总共生成: {len(combined_df)} 条数据")
    print(f"输出文件: {args.output}")
    print("=" * 60)


if __name__ == '__main__':
    main()
