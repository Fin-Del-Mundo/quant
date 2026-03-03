/**
 * @file thread_pool.cpp
 * @brief 线程池实现
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#include "quant/common/thread_pool.hpp"
#include <glog/logging.h>

namespace quant {
namespace common {

ThreadPool::ThreadPool(size_t num_threads)
    : stop_(false), active_tasks_(0) {
  // 如果未指定线程数，使用硬件并发数
  if (num_threads == 0) {
    num_threads = std::thread::hardware_concurrency();
    if (num_threads == 0) {
      num_threads = 4;  // 默认 4 个线程
    }
  }

  LOG(INFO) << "ThreadPool starting with " << num_threads << " threads";

  // 创建工作线程
  workers_.reserve(num_threads);
  for (size_t i = 0; i < num_threads; ++i) {
    workers_.emplace_back(&ThreadPool::worker_thread, this);
  }
}

ThreadPool::~ThreadPool() {
  {
    std::lock_guard<std::mutex> lock(mutex_);
    stop_ = true;
  }

  condition_.notify_all();

  // 等待所有线程结束
  for (auto& worker : workers_) {
    if (worker.joinable()) {
      worker.join();
    }
  }

  LOG(INFO) << "ThreadPool stopped";
}

void ThreadPool::worker_thread() {
  while (true) {
    std::function<void()> task;

    {
      std::unique_lock<std::mutex> lock(mutex_);
      condition_.wait(lock, [this] {
        return stop_ || !tasks_.empty();
      });

      if (stop_ && tasks_.empty()) {
        return;
      }

      task = std::move(tasks_.front());
      tasks_.pop();
    }

    active_tasks_.fetch_add(1, std::memory_order_relaxed);
    task();
    active_tasks_.fetch_sub(1, std::memory_order_relaxed);
  }
}

size_t ThreadPool::pending_tasks() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return tasks_.size() + active_tasks_.load(std::memory_order_relaxed);
}

void ThreadPool::wait_all() {
  while (pending_tasks() > 0) {
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }
}

}  // namespace common
}  // namespace quant
