/**
 * @file lock_free_queue.hpp
 * @brief 无锁队列（单生产者单消费者）
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#pragma once

#include <atomic>
#include <memory>
#include <vector>

namespace quant {
namespace common {

/**
 * @brief 无锁环形队列（SPSC - Single Producer Single Consumer）
 * @tparam T 元素类型
 *
 * 使用环形缓冲区实现，避免锁竞争，适合高频数据传递
 */
template<typename T>
class LockFreeQueue {
 public:
  /**
   * @brief 构造函数
   * @param capacity 队列容量（必须是 2 的幂次）
   */
  explicit LockFreeQueue(size_t capacity = 1024)
      : capacity_(round_up_power_of_2(capacity)),
        mask_(capacity_ - 1),
        buffer_(capacity_),
        head_(0),
        tail_(0) {}

  ~LockFreeQueue() = default;

  // 禁止拷贝和移动
  LockFreeQueue(const LockFreeQueue&) = delete;
  LockFreeQueue& operator=(const LockFreeQueue&) = delete;

  /**
   * @brief 入队（生产者调用）
   * @param item 要入队的元素
   * @return 是否成功（队列满时返回 false）
   */
  bool push(const T& item) {
    size_t current_tail = tail_.load(std::memory_order_relaxed);
    size_t next_tail = (current_tail + 1) & mask_;

    // 检查队列是否已满
    if (next_tail == head_.load(std::memory_order_acquire)) {
      return false;
    }

    buffer_[current_tail] = item;
    tail_.store(next_tail, std::memory_order_release);
    return true;
  }

  /**
   * @brief 入队（移动语义）
   */
  bool push(T&& item) {
    size_t current_tail = tail_.load(std::memory_order_relaxed);
    size_t next_tail = (current_tail + 1) & mask_;

    if (next_tail == head_.load(std::memory_order_acquire)) {
      return false;
    }

    buffer_[current_tail] = std::move(item);
    tail_.store(next_tail, std::memory_order_release);
    return true;
  }

  /**
   * @brief 出队（消费者调用）
   * @param item 输出参数，存储出队的元素
   * @return 是否成功（队列空时返回 false）
   */
  bool pop(T& item) {
    size_t current_head = head_.load(std::memory_order_relaxed);

    // 检查队列是否为空
    if (current_head == tail_.load(std::memory_order_acquire)) {
      return false;
    }

    item = std::move(buffer_[current_head]);
    head_.store((current_head + 1) & mask_, std::memory_order_release);
    return true;
  }

  /**
   * @brief 获取队列大小（近似值）
   */
  size_t size() const {
    size_t current_head = head_.load(std::memory_order_acquire);
    size_t current_tail = tail_.load(std::memory_order_acquire);
    return (current_tail - current_head) & mask_;
  }

  /**
   * @brief 检查队列是否为空
   */
  bool empty() const {
    return head_.load(std::memory_order_acquire) ==
           tail_.load(std::memory_order_acquire);
  }

  /**
   * @brief 获取队列容量
   */
  size_t capacity() const {
    return capacity_;
  }

 private:
  /**
   * @brief 将数字向上取整到最近的 2 的幂次
   */
  static size_t round_up_power_of_2(size_t n) {
    if (n == 0) return 1;
    n--;
    n |= n >> 1;
    n |= n >> 2;
    n |= n >> 4;
    n |= n >> 8;
    n |= n >> 16;
    n |= n >> 32;
    return n + 1;
  }

  const size_t capacity_;  ///< 队列容量
  const size_t mask_;      ///< 位掩码（capacity - 1）
  std::vector<T> buffer_;  ///< 环形缓冲区

  // 使用 alignas 避免伪共享（false sharing）
  alignas(64) std::atomic<size_t> head_;  ///< 队头索引
  alignas(64) std::atomic<size_t> tail_;  ///< 队尾索引
};

}  // namespace common
}  // namespace quant
