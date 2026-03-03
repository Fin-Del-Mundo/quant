/**
 * @file market_data_handler.hpp
 * @brief 行情数据处理器
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#pragma once

#include "quant/common/lock_free_queue.hpp"
#include "quant/market_data/tick_data.hpp"
#include <atomic>
#include <functional>
#include <memory>
#include <thread>
#include <unordered_map>
#include <vector>

namespace quant {
namespace market_data {

/**
 * @brief Tick 数据回调函数类型
 */
using TickCallback = std::function<void(const TickData&)>;

/**
 * @brief 行情数据处理器
 *
 * 从无锁队列中取出 Tick 数据，广播给所有订阅者
 * 使用独立线程处理，避免阻塞网络 I/O
 */
class MarketDataHandler {
 public:
  /**
   * @brief 构造函数
   * @param queue_size 队列大小
   */
  explicit MarketDataHandler(size_t queue_size = 4096);

  /**
   * @brief 析构函数
   */
  ~MarketDataHandler();

  // 禁止拷贝和移动
  MarketDataHandler(const MarketDataHandler&) = delete;
  MarketDataHandler& operator=(const MarketDataHandler&) = delete;

  /**
   * @brief 启动行情处理
   */
  void start();

  /**
   * @brief 停止行情处理
   */
  void stop();

  /**
   * @brief 推送 Tick 数据（由接收线程调用）
   * @param tick Tick 数据
   * @return 是否成功（队列满时返回 false）
   */
  bool push_tick(const TickData& tick);

  /**
   * @brief 注册回调
   * @param id 回调 ID
   * @param callback 回调函数
   */
  void register_callback(const std::string& id, TickCallback callback);

  /**
   * @brief 取消注册回调
   * @param id 回调 ID
   */
  void unregister_callback(const std::string& id);

  /**
   * @brief 获取队列大小
   */
  size_t queue_size() const {
    return tick_queue_->size();
  }

  /**
   * @brief 获取已处理的 Tick 数量
   */
  uint64_t processed_count() const {
    return processed_count_.load(std::memory_order_relaxed);
  }

  /**
   * @brief 获取已处理的 Tick 数量（别名）
   */
  uint64_t get_tick_count() const {
    return processed_count();
  }

 private:
  /**
   * @brief 处理线程函数
   */
  void process_thread();

  std::unique_ptr<common::LockFreeQueue<TickData>> tick_queue_;
  std::unordered_map<std::string, TickCallback> callbacks_;
  std::thread process_thread_;
  std::atomic<bool> running_;
  std::atomic<uint64_t> processed_count_;
};

}  // namespace market_data
}  // namespace quant
