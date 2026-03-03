/**
 * @file strategy_engine.cpp
 * @brief 策略引擎实现
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#include "quant/strategy/strategy_engine.hpp"
#include "quant/common/logger.hpp"

namespace quant {
namespace strategy {

StrategyEngine::StrategyEngine(std::shared_ptr<market_data::MarketDataHandler> md_handler)
    : md_handler_(md_handler), running_(false) {
  LOG_INFO << "StrategyEngine created";
}

StrategyEngine::~StrategyEngine() {
  stop();
}

void StrategyEngine::add_strategy(std::shared_ptr<StrategyInterface> strategy) {
  std::lock_guard<std::mutex> lock(mutex_);

  std::string strategy_id = strategy->get_id();
  if (strategies_.find(strategy_id) != strategies_.end()) {
    LOG_WARN << "Strategy already exists: " << strategy_id;
    return;
  }

  strategies_[strategy_id] = strategy;
  LOG_INFO << "Added strategy: " << strategy_id;

  // 如果引擎已经运行，订阅该策略需要的股票
  if (running_) {
    auto symbols = strategy->get_subscribed_symbols();
    for (const auto& symbol : symbols) {
      LOG_INFO << "Strategy " << strategy_id << " subscribes to: " << symbol;
    }
  }
}

void StrategyEngine::remove_strategy(const std::string& strategy_id) {
  std::lock_guard<std::mutex> lock(mutex_);

  auto it = strategies_.find(strategy_id);
  if (it == strategies_.end()) {
    LOG_WARN << "Strategy not found: " << strategy_id;
    return;
  }

  strategies_.erase(it);
  LOG_INFO << "Removed strategy: " << strategy_id;
}

void StrategyEngine::start() {
  if (running_.exchange(true)) {
    LOG_WARN << "StrategyEngine already running";
    return;
  }

  LOG_INFO << "StrategyEngine starting...";

  // 初始化所有策略
  {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto& [id, strategy] : strategies_) {
      try {
        strategy->on_init();
        strategy->start();
        LOG_INFO << "Strategy initialized: " << id;
      } catch (const std::exception& e) {
        LOG_ERROR << "Failed to initialize strategy " << id << ": " << e.what();
      }
    }
  }

  // 注册行情数据回调
  md_handler_->register_callback("strategy_engine",
                                 std::bind(&StrategyEngine::on_tick, this, std::placeholders::_1));

  LOG_INFO << "StrategyEngine started with " << strategies_.size() << " strategies";
}

void StrategyEngine::stop() {
  if (!running_.exchange(false)) {
    return;
  }

  LOG_INFO << "StrategyEngine stopping...";

  // 取消注册回调
  md_handler_->unregister_callback("strategy_engine");

  // 停止所有策略
  {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto& [id, strategy] : strategies_) {
      try {
        strategy->stop();
        LOG_INFO << "Strategy stopped: " << id;
      } catch (const std::exception& e) {
        LOG_ERROR << "Error stopping strategy " << id << ": " << e.what();
      }
    }
  }

  LOG_INFO << "StrategyEngine stopped";
}

std::vector<Signal> StrategyEngine::collect_signals() {
  std::vector<Signal> all_signals;

  std::lock_guard<std::mutex> lock(mutex_);
  for (auto& [id, strategy] : strategies_) {
    try {
      auto signals = strategy->get_signals();
      all_signals.insert(all_signals.end(), signals.begin(), signals.end());
    } catch (const std::exception& e) {
      LOG_ERROR << "Error collecting signals from " << id << ": " << e.what();
    }
  }

  return all_signals;
}

void StrategyEngine::on_tick(const market_data::TickData& tick) {
  std::lock_guard<std::mutex> lock(mutex_);

  for (auto& [id, strategy] : strategies_) {
    try {
      // 检查策略是否订阅了该股票
      auto symbols = strategy->get_subscribed_symbols();
      if (std::find(symbols.begin(), symbols.end(), tick.symbol) != symbols.end()) {
        strategy->on_tick(tick);
      }
    } catch (const std::exception& e) {
      LOG_ERROR << "Error in strategy " << id << " on_tick: " << e.what();
    }
  }
}

}  // namespace strategy
}  // namespace quant
