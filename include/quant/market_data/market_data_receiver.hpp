/**
 * @file market_data_receiver.hpp
 * @brief 行情数据接收器接口
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#pragma once

#include "quant/common/types.hpp"
#include "quant/market_data/tick_data.hpp"
#include <functional>
#include <memory>

namespace quant {
namespace market_data {

/**
 * @brief 行情数据接收器接口（纯虚类）
 *
 * 用户需要继承此接口实现自定义的数据接收逻辑
 * 例如：从 CTP、东方财富 API、CSV 文件等接收数据
 */
class MarketDataReceiver {
 public:
  virtual ~MarketDataReceiver() = default;

  /**
   * @brief 启动数据接收
   */
  virtual void start() = 0;

  /**
   * @brief 停止数据接收
   */
  virtual void stop() = 0;

  /**
   * @brief 订阅股票
   * @param symbol 股票代码
   */
  virtual void subscribe(const Symbol& symbol) = 0;

  /**
   * @brief 取消订阅
   * @param symbol 股票代码
   */
  virtual void unsubscribe(const Symbol& symbol) = 0;

  /**
   * @brief 设置 Tick 数据回调
   * @param callback 回调函数
   */
  void set_tick_callback(std::function<void(const TickData&)> callback) {
    tick_callback_ = callback;
  }

 protected:
  /**
   * @brief 推送 Tick 数据（子类调用）
   * @param tick Tick 数据
   */
  void push_tick(const TickData& tick) {
    if (tick_callback_) {
      tick_callback_(tick);
    }
  }

 private:
  std::function<void(const TickData&)> tick_callback_;
};

}  // namespace market_data
}  // namespace quant
