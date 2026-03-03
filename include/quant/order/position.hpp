/**
 * @file position.hpp
 * @brief 持仓结构定义（支持 A 股 T+1 制度）
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#pragma once

#include "quant/common/types.hpp"
#include <atomic>

namespace quant {
namespace order {

/**
 * @brief 持仓信息
 *
 * 支持 A 股 T+1 制度：
 * - total_volume: 总持仓
 * - available_volume: 可用持仓（T+1 后可卖）
 * - frozen_volume: 冻结持仓（今日买入，明日才能卖）
 */
struct Position {
  Symbol symbol;                          ///< 股票代码
  std::atomic<Volume> total_volume;       ///< 总持仓
  std::atomic<Volume> available_volume;   ///< 可用持仓
  std::atomic<Volume> frozen_volume;      ///< 冻结持仓（今日买入）
  Price avg_cost;                         ///< 平均成本（分）
  int64_t total_cost;                     ///< 总成本（分）
  Timestamp last_update;                  ///< 最后更新时间

  /**
   * @brief 构造函数
   */
  Position()
      : total_volume(0),
        available_volume(0),
        frozen_volume(0),
        avg_cost(0),
        total_cost(0),
        last_update(now()) {}

  explicit Position(const Symbol& sym)
      : symbol(sym),
        total_volume(0),
        available_volume(0),
        frozen_volume(0),
        avg_cost(0),
        total_cost(0),
        last_update(now()) {}

  /**
   * @brief 买入更新持仓
   * @param vol 买入数量
   * @param price 买入价格
   */
  void on_buy(Volume vol, Price price) {
    total_volume.fetch_add(vol, std::memory_order_relaxed);
    frozen_volume.fetch_add(vol, std::memory_order_relaxed);
    total_cost += vol * price;

    Volume total = total_volume.load(std::memory_order_relaxed);
    if (total > 0) {
      avg_cost = total_cost / total;
    }

    last_update = now();
  }

  /**
   * @brief 卖出更新持仓
   * @param vol 卖出数量
   */
  void on_sell(Volume vol) {
    total_volume.fetch_sub(vol, std::memory_order_relaxed);
    available_volume.fetch_sub(vol, std::memory_order_relaxed);

    Volume total = total_volume.load(std::memory_order_relaxed);
    if (total > 0) {
      total_cost = total * avg_cost;
    } else {
      total_cost = 0;
      avg_cost = 0;
    }

    last_update = now();
  }

  /**
   * @brief T+1 解冻（每日开盘前调用）
   *
   * 将昨日买入的冻结持仓转为可用持仓
   */
  void unfreeze() {
    Volume frozen = frozen_volume.exchange(0, std::memory_order_relaxed);
    available_volume.fetch_add(frozen, std::memory_order_relaxed);
    last_update = now();
  }

  /**
   * @brief 检查是否可以卖出指定数量
   * @param vol 卖出数量
   * @return 是否可以卖出
   */
  bool can_sell(Volume vol) const {
    return available_volume.load(std::memory_order_relaxed) >= vol;
  }

  /**
   * @brief 计算持仓市值
   * @param current_price 当前价格
   * @return 市值（分）
   */
  int64_t market_value(Price current_price) const {
    return total_volume.load(std::memory_order_relaxed) * current_price;
  }

  /**
   * @brief 计算浮动盈亏
   * @param current_price 当前价格
   * @return 盈亏（分）
   */
  int64_t unrealized_pnl(Price current_price) const {
    return market_value(current_price) - total_cost;
  }

  /**
   * @brief 计算收益率
   * @param current_price 当前价格
   * @return 收益率（百分比）
   */
  double return_rate(Price current_price) const {
    if (total_cost > 0) {
      return (static_cast<double>(unrealized_pnl(current_price)) / total_cost) * 100.0;
    }
    return 0.0;
  }
};

}  // namespace order
}  // namespace quant
