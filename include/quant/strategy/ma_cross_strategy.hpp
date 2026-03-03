/**
 * @file ma_cross_strategy.hpp
 * @brief 双均线交叉策略
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#pragma once

#include "quant/strategy/strategy_interface.hpp"
#include <deque>
#include <mutex>

namespace quant {
namespace strategy {

/**
 * @brief 双均线交叉策略
 *
 * 经典的技术分析策略：
 * - 短期均线上穿长期均线：买入信号（金叉）
 * - 短期均线下穿长期均线：卖出信号（死叉）
 */
class MaCrossStrategy : public StrategyInterface {
 public:
  /**
   * @brief 构造函数
   * @param strategy_id 策略 ID
   * @param symbol 股票代码
   * @param short_period 短期均线周期
   * @param long_period 长期均线周期
   * @param position_size 每次交易数量（股）
   */
  MaCrossStrategy(const std::string& strategy_id,
                  const Symbol& symbol,
                  size_t short_period = 5,
                  size_t long_period = 20,
                  Volume position_size = 10000);

  ~MaCrossStrategy() override = default;

  void on_init() override;
  void on_tick(const market_data::TickData& tick) override;
  void on_order_filled(const order::Order& order) override;
  void on_timer() override;
  std::string get_id() const override;
  std::vector<Signal> get_signals() override;
  std::vector<Symbol> get_subscribed_symbols() const override;
  void start() override;
  void stop() override;

 private:
  /**
   * @brief 计算均线
   * @param prices 价格序列
   * @return 均线值（分）
   */
  Price calculate_ma(const std::deque<Price>& prices) const;

  /**
   * @brief 检查交叉信号
   */
  void check_cross_signal();

  std::string strategy_id_;       ///< 策略 ID
  Symbol symbol_;                 ///< 股票代码
  size_t short_period_;           ///< 短期均线周期
  size_t long_period_;            ///< 长期均线周期
  Volume position_size_;          ///< 每次交易数量

  std::deque<Price> prices_;      ///< 价格序列
  Price short_ma_;                ///< 短期均线
  Price long_ma_;                 ///< 长期均线
  Price prev_short_ma_;           ///< 上一个短期均线
  Price prev_long_ma_;            ///< 上一个长期均线

  std::vector<Signal> signals_;   ///< 待发送的信号
  std::mutex mutex_;              ///< 互斥锁

  bool has_position_;             ///< 是否持仓
  size_t tick_count_;             ///< Tick 计数
};

}  // namespace strategy
}  // namespace quant
