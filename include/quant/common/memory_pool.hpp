/**
 * @file memory_pool.hpp
 * @brief 内存池（对象池）
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#pragma once

#include <memory>
#include <mutex>
#include <vector>

namespace quant {
namespace common {

/**
 * @brief 简单的对象池实现
 * @tparam T 对象类型
 *
 * 预分配对象，减少频繁的内存分配和释放
 */
template<typename T>
class MemoryPool {
 public:
  /**
   * @brief 构造函数
   * @param initial_size 初始对象数量
   */
  explicit MemoryPool(size_t initial_size = 1024)
      : block_size_(initial_size) {
    allocate_block();
  }

  ~MemoryPool() = default;

  // 禁止拷贝和移动
  MemoryPool(const MemoryPool&) = delete;
  MemoryPool& operator=(const MemoryPool&) = delete;

  /**
   * @brief 分配对象
   * @return 对象指针
   */
  std::shared_ptr<T> allocate() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (free_list_.empty()) {
      allocate_block();
    }

    auto ptr = free_list_.back();
    free_list_.pop_back();

    // 使用自定义删除器，归还到池中
    return std::shared_ptr<T>(ptr, [this](T* p) {
      this->deallocate(p);
    });
  }

  /**
   * @brief 释放对象（归还到池中）
   * @param ptr 对象指针
   */
  void deallocate(T* ptr) {
    std::lock_guard<std::mutex> lock(mutex_);
    free_list_.push_back(ptr);
  }

  /**
   * @brief 获取池中可用对象数量
   */
  size_t available() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return free_list_.size();
  }

 private:
  /**
   * @brief 分配一个新的内存块
   */
  void allocate_block() {
    auto block = std::make_unique<T[]>(block_size_);
    for (size_t i = 0; i < block_size_; ++i) {
      free_list_.push_back(&block[i]);
    }
    blocks_.push_back(std::move(block));
  }

  size_t block_size_;                           ///< 每个块的大小
  std::vector<std::unique_ptr<T[]>> blocks_;    ///< 内存块列表
  std::vector<T*> free_list_;                   ///< 空闲对象列表
  mutable std::mutex mutex_;                    ///< 互斥锁
};

}  // namespace common
}  // namespace quant
