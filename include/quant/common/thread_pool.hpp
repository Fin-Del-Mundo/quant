/**
 * @file thread_pool.hpp
 * @brief 线程池
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#pragma once

#include <atomic>
#include <condition_variable>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

namespace quant {
namespace common {

/**
 * @brief 线程池
 *
 * 用于并行执行任务，支持任务队列和异步结果获取
 */
class ThreadPool {
 public:
  /**
   * @brief 构造函数
   * @param num_threads 线程数量（0 表示使用硬件并发数）
   */
  explicit ThreadPool(size_t num_threads = 0);

  /**
   * @brief 析构函数（等待所有任务完成）
   */
  ~ThreadPool();

  // 禁止拷贝和移动
  ThreadPool(const ThreadPool&) = delete;
  ThreadPool& operator=(const ThreadPool&) = delete;

  /**
   * @brief 提交任务
   * @tparam F 函数类型
   * @tparam Args 参数类型
   * @param f 函数
   * @param args 参数
   * @return future 对象，用于获取异步结果
   */
  template<typename F, typename... Args>
  auto submit(F&& f, Args&&... args)
      -> std::future<typename std::invoke_result<F, Args...>::type>;

  /**
   * @brief 获取线程数量
   */
  size_t size() const { return workers_.size(); }

  /**
   * @brief 获取待处理任务数量
   */
  size_t pending_tasks() const;

  /**
   * @brief 等待所有任务完成
   */
  void wait_all();

 private:
  /**
   * @brief 工作线程函数
   */
  void worker_thread();

  std::vector<std::thread> workers_;              ///< 工作线程
  std::queue<std::function<void()>> tasks_;       ///< 任务队列
  mutable std::mutex mutex_;                      ///< 互斥锁（mutable 以支持 const 方法）
  std::condition_variable condition_;             ///< 条件变量
  std::atomic<bool> stop_;                        ///< 停止标志
  std::atomic<size_t> active_tasks_;              ///< 活跃任务数
};

// 模板实现
template<typename F, typename... Args>
auto ThreadPool::submit(F&& f, Args&&... args)
    -> std::future<typename std::invoke_result<F, Args...>::type> {
  using return_type = typename std::invoke_result<F, Args...>::type;

  auto task = std::make_shared<std::packaged_task<return_type()>>(
      std::bind(std::forward<F>(f), std::forward<Args>(args)...));

  std::future<return_type> result = task->get_future();

  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (stop_) {
      throw std::runtime_error("ThreadPool is stopped");
    }
    tasks_.emplace([task]() { (*task)(); });
  }

  condition_.notify_one();
  return result;
}

}  // namespace common
}  // namespace quant
