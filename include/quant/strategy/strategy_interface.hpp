/**
 * @file strategy_interface.hpp
 * @brief 策略接口定义
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#pragma once

#include "quant/market_data/tick_data.hpp"
#include "quant/order/order.hpp"
#include "quant/strategy/signal.hpp"
#include <memory>
#include <string>
#include <vector>

namespace quant {
namespace strategy {

/**
 * @brief 策略接口（纯虚类）
 *
 * 用户需要继承此接口实现自定义策略
 */
class StrategyInterface {
 public:
  virtual ~StrategyInterface() = default;

  /**
   * @brief 初始化策略
   */
  virtual void on_init() = 0;

  /**
   * @brief 处理 Tick 数据
   * @param tick Tick 数据
   */
  virtual void on_tick(const market_data::TickData& tick) = 0;

  /**
   * @brief 处理订单成交
   * @param order 订单信息
   */
  virtual void on_order_filled(const order::Order& order) = 0;

  /**
   * @brief 定时器回调（每秒调用一次）
   */
  virtual void on_timer() = 0;

  /**
   * @brief 获取策略 ID
   */
  virtual std::string get_id() const = 0;

  /**
   * @brief 获取交易信号
   * @return 信号列表
   */
  virtual std::vector<Signal> get_signals() = 0;

  /**
   * @brief 获取策略订阅的股票列表
   */
  virtual std::vector<Symbol> get_subscribed_symbols() const = 0;

  /**
   * @brief 启动策略
   */
  virtual void start() {}

  /**
   * @brief 停止策略
   */
  virtual void stop() {}
};

}  // namespace strategy
}  // namespace quant
