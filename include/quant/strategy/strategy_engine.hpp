/**
 * @file strategy_engine.hpp
 * @brief 策略引擎
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#pragma once

#include "quant/market_data/market_data_handler.hpp"
#include "quant/strategy/signal.hpp"
#include "quant/strategy/strategy_interface.hpp"
#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace quant {
namespace strategy {

/**
 * @brief 策略引擎
 *
 * 管理多个策略实例，分发行情数据，收集交易信号
 */
class StrategyEngine {
 public:
  /**
   * @brief 构造函数
   * @param md_handler 行情数据处理器
   */
  explicit StrategyEngine(std::shared_ptr<market_data::MarketDataHandler> md_handler);

  /**
   * @brief 析构函数
   */
  ~StrategyEngine();

  /**
   * @brief 添加策略
   * @param strategy 策略实例
   */
  void add_strategy(std::shared_ptr<StrategyInterface> strategy);

  /**
   * @brief 移除策略
   * @param strategy_id 策略 ID
   */
  void remove_strategy(const std::string& strategy_id);

  /**
   * @brief 启动策略引擎
   */
  void start();

  /**
   * @brief 停止策略引擎
   */
  void stop();

  /**
   * @brief 收集所有策略的交易信号
   * @return 信号列表
   */
  std::vector<Signal> collect_signals();

 private:
  /**
   * @brief Tick 数据回调
   * @param tick Tick 数据
   */
  void on_tick(const market_data::TickData& tick);

  std::shared_ptr<market_data::MarketDataHandler> md_handler_;  ///< 行情处理器
  std::unordered_map<std::string, std::shared_ptr<StrategyInterface>> strategies_;  ///< 策略列表
  std::mutex mutex_;  ///< 互斥锁
  std::atomic<bool> running_;  ///< 运行状态
};

}  // namespace strategy
}  // namespace quant
