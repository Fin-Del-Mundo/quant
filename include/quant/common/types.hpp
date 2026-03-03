/**
 * @file types.hpp
 * @brief 基础类型定义
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#pragma once

#include <chrono>
#include <cstdint>
#include <string>

namespace quant {

/**
 * @brief 时间戳类型（微秒精度）
 */
using Timestamp = std::chrono::time_point<std::chrono::system_clock, std::chrono::microseconds>;

/**
 * @brief 价格类型（单位：分，避免浮点误差）
 * 例如：100.50 元表示为 10050 分
 */
using Price = int64_t;

/**
 * @brief 数量类型（股数）
 */
using Volume = int64_t;

/**
 * @brief 订单 ID 类型
 */
using OrderId = uint64_t;

/**
 * @brief 股票代码类型
 * 例如："600000.SH"（浦发银行）、"000001.SZ"（平安银行）
 */
using Symbol = std::string;

/**
 * @brief 交易方向
 */
enum class Direction : uint8_t {
  BUY = 0,   ///< 买入
  SELL = 1   ///< 卖出
};

/**
 * @brief 订单状态
 */
enum class OrderStatus : uint8_t {
  PENDING = 0,     ///< 待提交
  SUBMITTED = 1,   ///< 已提交
  PARTIAL = 2,     ///< 部分成交
  FILLED = 3,      ///< 完全成交
  CANCELLED = 4,   ///< 已撤销
  REJECTED = 5     ///< 被拒绝
};

/**
 * @brief 订单类型
 */
enum class OrderType : uint8_t {
  LIMIT = 0,    ///< 限价单
  MARKET = 1    ///< 市价单
};

/**
 * @brief 信号类型
 */
enum class SignalType : uint8_t {
  OPEN_LONG = 0,   ///< 开多（买入）
  CLOSE_LONG = 1,  ///< 平多（卖出）
  NONE = 2         ///< 无信号
};

/**
 * @brief 获取当前时间戳（微秒）
 */
inline Timestamp now() {
  return std::chrono::time_point_cast<std::chrono::microseconds>(
      std::chrono::system_clock::now());
}

/**
 * @brief 将价格从元转换为分
 */
inline Price yuan_to_fen(double yuan) {
  return static_cast<Price>(yuan * 100);
}

/**
 * @brief 将价格从分转换为元
 */
inline double fen_to_yuan(Price fen) {
  return static_cast<double>(fen) / 100.0;
}

}  // namespace quant
