/**
 * @file tick_data.hpp
 * @brief Tick 数据结构（针对 A 股优化）
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#pragma once

#include "quant/common/types.hpp"
#include <array>
#include <cstring>

namespace quant {
namespace market_data {

/**
 * @brief Tick 数据结构
 *
 * 包含 A 股五档行情、涨跌停价等信息
 * 使用缓存行对齐优化，避免伪共享
 */
struct TickData {
  Symbol symbol;                      ///< 股票代码
  Timestamp timestamp;                ///< 时间戳

  Price last_price;                   ///< 最新价（分）
  Volume volume;                      ///< 成交量（股）
  int64_t turnover;                   ///< 成交额（分）

  // 五档行情
  std::array<Price, 5> bid_prices;    ///< 买一到买五价格
  std::array<Volume, 5> bid_volumes;  ///< 买一到买五数量
  std::array<Price, 5> ask_prices;    ///< 卖一到卖五价格
  std::array<Volume, 5> ask_volumes;  ///< 卖一到卖五数量

  Price open_price;                   ///< 开盘价
  Price high_price;                   ///< 最高价
  Price low_price;                    ///< 最低价
  Price pre_close;                    ///< 昨收价

  Price upper_limit;                  ///< 涨停价
  Price lower_limit;                  ///< 跌停价

  /**
   * @brief 计算中间价
   */
  Price mid_price() const {
    if (bid_prices[0] > 0 && ask_prices[0] > 0) {
      return (bid_prices[0] + ask_prices[0]) / 2;
    }
    return last_price;
  }

  /**
   * @brief 检查是否涨停
   */
  bool is_upper_limit() const {
    return last_price >= upper_limit && upper_limit > 0;
  }

  /**
   * @brief 检查是否跌停
   */
  bool is_lower_limit() const {
    return last_price <= lower_limit && lower_limit > 0;
  }

  /**
   * @brief 计算涨跌幅（百分比）
   */
  double change_percent() const {
    if (pre_close > 0) {
      return (static_cast<double>(last_price - pre_close) / pre_close) * 100.0;
    }
    return 0.0;
  }

  /**
   * @brief 获取买一价
   */
  Price bid_price() const { return bid_prices[0]; }

  /**
   * @brief 获取卖一价
   */
  Price ask_price() const { return ask_prices[0]; }

  /**
   * @brief 获取买一量
   */
  Volume bid_volume() const { return bid_volumes[0]; }

  /**
   * @brief 获取卖一量
   */
  Volume ask_volume() const { return ask_volumes[0]; }

} __attribute__((aligned(64)));  // 缓存行对齐

}  // namespace market_data
}  // namespace quant
