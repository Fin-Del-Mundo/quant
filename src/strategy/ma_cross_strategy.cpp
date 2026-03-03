/**
 * @file ma_cross_strategy.cpp
 * @brief 双均线交叉策略实现
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#include "quant/strategy/ma_cross_strategy.hpp"
#include "quant/common/logger.hpp"
#include <numeric>

namespace quant {
namespace strategy {

MaCrossStrategy::MaCrossStrategy(const std::string& strategy_id,
                                 const Symbol& symbol,
                                 size_t short_period,
                                 size_t long_period,
                                 Volume position_size)
    : strategy_id_(strategy_id),
      symbol_(symbol),
      short_period_(short_period),
      long_period_(long_period),
      position_size_(position_size),
      short_ma_(0),
      long_ma_(0),
      prev_short_ma_(0),
      prev_long_ma_(0),
      has_position_(false),
      tick_count_(0) {
  LOG_INFO << "MaCrossStrategy created: " << strategy_id_
           << ", symbol=" << symbol_
           << ", short_period=" << short_period_
           << ", long_period=" << long_period_;
}

void MaCrossStrategy::on_init() {
  LOG_INFO << "MaCrossStrategy initialized: " << strategy_id_;
  prices_.clear();
  signals_.clear();
  has_position_ = false;
  tick_count_ = 0;
}

void MaCrossStrategy::on_tick(const market_data::TickData& tick) {
  std::lock_guard<std::mutex> lock(mutex_);

  // 只处理订阅的股票
  if (tick.symbol != symbol_) {
    return;
  }

  tick_count_++;

  // 添加最新价格
  prices_.push_back(tick.last_price);

  // 保持价格序列长度不超过长期均线周期
  if (prices_.size() > long_period_) {
    prices_.pop_front();
  }

  // 需要足够的数据才能计算均线
  if (prices_.size() < long_period_) {
    return;
  }

  // 保存上一次的均线值
  prev_short_ma_ = short_ma_;
  prev_long_ma_ = long_ma_;

  // 计算短期均线
  std::deque<Price> short_prices(prices_.end() - short_period_, prices_.end());
  short_ma_ = calculate_ma(short_prices);

  // 计算长期均线
  long_ma_ = calculate_ma(prices_);

  // 检查交叉信号
  if (prev_short_ma_ > 0 && prev_long_ma_ > 0) {
    check_cross_signal();
  }

  // 每100个Tick输出一次状态
  if (tick_count_ % 100 == 0) {
    LOG_INFO << "Strategy " << strategy_id_
             << " | Tick: " << tick_count_
             << " | Price: " << tick.last_price / 100.0
             << " | MA(" << short_period_ << "): " << short_ma_ / 100.0
             << " | MA(" << long_period_ << "): " << long_ma_ / 100.0
             << " | Position: " << (has_position_ ? "YES" : "NO");
  }
}

void MaCrossStrategy::on_order_filled(const order::Order& order) {
  std::lock_guard<std::mutex> lock(mutex_);

  LOG_INFO << "Strategy " << strategy_id_ << " order filled: "
           << order.symbol << " "
           << (order.direction == Direction::BUY ? "BUY" : "SELL")
           << " " << order.filled_volume << " @ " << order.price / 100.0;

  // 更新持仓状态
  if (order.direction == Direction::BUY) {
    has_position_ = true;
  } else {
    has_position_ = false;
  }
}

void MaCrossStrategy::on_timer() {
  // 定时器回调（暂不使用）
}

std::string MaCrossStrategy::get_id() const {
  return strategy_id_;
}

std::vector<Signal> MaCrossStrategy::get_signals() {
  std::lock_guard<std::mutex> lock(mutex_);
  std::vector<Signal> result = std::move(signals_);
  signals_.clear();
  return result;
}

std::vector<Symbol> MaCrossStrategy::get_subscribed_symbols() const {
  return {symbol_};
}

void MaCrossStrategy::start() {
  LOG_INFO << "MaCrossStrategy started: " << strategy_id_;
}

void MaCrossStrategy::stop() {
  LOG_INFO << "MaCrossStrategy stopped: " << strategy_id_;
}

Price MaCrossStrategy::calculate_ma(const std::deque<Price>& prices) const {
  if (prices.empty()) {
    return 0;
  }

  Price sum = std::accumulate(prices.begin(), prices.end(), Price(0));
  return sum / static_cast<Price>(prices.size());
}

void MaCrossStrategy::check_cross_signal() {
  // 金叉：短期均线上穿长期均线，买入信号
  if (prev_short_ma_ <= prev_long_ma_ && short_ma_ > long_ma_ && !has_position_) {
    Signal signal;
    signal.symbol = symbol_;
    signal.type = SignalType::OPEN_LONG;
    signal.price = 0;  // 市价
    signal.volume = position_size_;
    signal.strategy_id = strategy_id_;
    signal.timestamp = now();
    signal.confidence = 0.8;

    signals_.push_back(signal);

    LOG_INFO << "🔔 Golden Cross detected! "
             << "MA(" << short_period_ << ")=" << short_ma_ / 100.0
             << " > MA(" << long_period_ << ")=" << long_ma_ / 100.0
             << " | Signal: BUY " << position_size_ << " shares";
  }
  // 死叉：短期均线下穿长期均线，卖出信号
  else if (prev_short_ma_ >= prev_long_ma_ && short_ma_ < long_ma_ && has_position_) {
    Signal signal;
    signal.symbol = symbol_;
    signal.type = SignalType::CLOSE_LONG;
    signal.price = 0;  // 市价
    signal.volume = position_size_;
    signal.strategy_id = strategy_id_;
    signal.timestamp = now();
    signal.confidence = 0.8;

    signals_.push_back(signal);

    LOG_INFO << "🔔 Death Cross detected! "
             << "MA(" << short_period_ << ")=" << short_ma_ / 100.0
             << " < MA(" << long_period_ << ")=" << long_ma_ / 100.0
             << " | Signal: SELL " << position_size_ << " shares";
  }
}

}  // namespace strategy
}  // namespace quant
