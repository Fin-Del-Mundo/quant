/**
 * @file market_data_handler.cpp
 * @brief 行情数据处理器实现
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#include "quant/market_data/market_data_handler.hpp"
#include "quant/common/logger.hpp"
#include <chrono>

namespace quant {
namespace market_data {

MarketDataHandler::MarketDataHandler(size_t queue_size)
    : tick_queue_(std::make_unique<common::LockFreeQueue<TickData>>(queue_size)),
      running_(false),
      processed_count_(0) {
  LOG_INFO << "MarketDataHandler created with queue size: " << queue_size;
}

MarketDataHandler::~MarketDataHandler() {
  stop();
}

void MarketDataHandler::start() {
  if (running_.exchange(true)) {
    LOG_WARN << "MarketDataHandler already running";
    return;
  }

  LOG_INFO << "MarketDataHandler starting...";
  process_thread_ = std::thread(&MarketDataHandler::process_thread, this);
}

void MarketDataHandler::stop() {
  if (!running_.exchange(false)) {
    return;
  }

  LOG_INFO << "MarketDataHandler stopping...";

  if (process_thread_.joinable()) {
    process_thread_.join();
  }

  LOG_INFO << "MarketDataHandler stopped. Processed " << processed_count_ << " ticks";
}

bool MarketDataHandler::push_tick(const TickData& tick) {
  return tick_queue_->push(tick);
}

void MarketDataHandler::register_callback(const std::string& id, TickCallback callback) {
  callbacks_[id] = callback;
  LOG_INFO << "Registered callback: " << id;
}

void MarketDataHandler::unregister_callback(const std::string& id) {
  callbacks_.erase(id);
  LOG_INFO << "Unregistered callback: " << id;
}

void MarketDataHandler::process_thread() {
  LOG_INFO << "MarketDataHandler process thread started";

  TickData tick;
  while (running_) {
    if (tick_queue_->pop(tick)) {
      // 广播给所有订阅者
      for (const auto& [id, callback] : callbacks_) {
        try {
          callback(tick);
        } catch (const std::exception& e) {
          LOG_ERROR << "Callback " << id << " threw exception: " << e.what();
        }
      }

      processed_count_.fetch_add(1, std::memory_order_relaxed);
    } else {
      // 队列为空，短暂休眠避免 CPU 空转
      std::this_thread::sleep_for(std::chrono::microseconds(100));
    }
  }

  LOG_INFO << "MarketDataHandler process thread stopped";
}

}  // namespace market_data
}  // namespace quant
