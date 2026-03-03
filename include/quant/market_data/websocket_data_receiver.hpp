/**
 * @file websocket_data_receiver.hpp
 * @brief WebSocket 数据接收器（用于实时行情）
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#pragma once

#include "quant/market_data/market_data_receiver.hpp"
#include "quant/market_data/market_data_handler.hpp"
#include <event2/event.h>
#include <event2/bufferevent.h>
#include <event2/buffer.h>
#include <event2/dns.h>
#include <atomic>
#include <thread>
#include <unordered_set>
#include <functional>

namespace quant {
namespace market_data {

/**
 * @brief WebSocket 数据接收器基类
 *
 * 使用 libevent 实现异步 WebSocket 连接
 * 子类需要实现具体的协议解析（如新浪财经、东方财富等）
 */
class WebSocketDataReceiver : public MarketDataReceiver {
 public:
  /**
   * @brief 构造函数
   * @param url WebSocket URL（如 ws://hq.sinajs.cn/...）
   * @param handler 行情处理器
   */
  WebSocketDataReceiver(const std::string& url,
                        std::shared_ptr<MarketDataHandler> handler);

  virtual ~WebSocketDataReceiver();

  void start() override;
  void stop() override;
  void subscribe(const Symbol& symbol) override;
  void unsubscribe(const Symbol& symbol) override;

  /**
   * @brief 检查是否已连接
   */
  bool is_connected() const { return connected_; }

 protected:
  /**
   * @brief 解析 WebSocket 消息（子类实现）
   * @param data 消息数据
   * @param len 数据长度
   */
  virtual void parse_message(const char* data, size_t len) = 0;

  /**
   * @brief 构建订阅消息（子类实现）
   * @param symbol 股票代码
   * @return 订阅消息
   */
  virtual std::string build_subscribe_message(const Symbol& symbol) = 0;

  /**
   * @brief 发送消息
   */
  void send_message(const std::string& message);

  /**
   * @brief 推送 Tick 数据到处理器
   */
  void push_tick_to_handler(const TickData& tick);

  std::shared_ptr<MarketDataHandler> handler_;
  std::unordered_set<Symbol> subscribed_symbols_;

 private:
  /**
   * @brief 事件循环线程
   */
  void event_loop_thread();

  /**
   * @brief libevent 回调函数
   */
  static void read_callback(struct bufferevent* bev, void* ctx);
  static void event_callback(struct bufferevent* bev, short events, void* ctx);

  std::string url_;
  std::thread event_thread_;
  std::atomic<bool> running_;
  std::atomic<bool> connected_;

  // libevent 相关
  struct event_base* event_base_;
  struct bufferevent* bev_;
  struct evdns_base* dns_base_;
};

/**
 * @brief 新浪财经 WebSocket 接收器示例
 *
 * 注意：这是一个简化的示例实现
 * 实际使用时需要根据具体 API 文档调整
 */
class SinaWebSocketReceiver : public WebSocketDataReceiver {
 public:
  SinaWebSocketReceiver(std::shared_ptr<MarketDataHandler> handler)
      : WebSocketDataReceiver("ws://hq.sinajs.cn/wskt", handler) {}

 protected:
  void parse_message(const char* data, size_t len) override;
  std::string build_subscribe_message(const Symbol& symbol) override;
};

}  // namespace market_data
}  // namespace quant
