/**
 * @file signal.hpp
 * @brief 交易信号定义
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#pragma once

#include "quant/common/types.hpp"

namespace quant {
namespace strategy {

/**
 * @brief 交易信号
 */
struct Signal {
  Symbol symbol;              ///< 股票代码
  SignalType type;            ///< 信号类型
  Price price;                ///< 目标价格（0 表示市价）
  Volume volume;              ///< 目标数量
  std::string strategy_id;    ///< 策略 ID
  Timestamp timestamp;        ///< 信号生成时间
  double confidence;          ///< 信号置信度（0-1）

  /**
   * @brief 构造函数
   */
  Signal()
      : type(SignalType::NONE),
        price(0),
        volume(0),
        timestamp(now()),
        confidence(0.0) {}

  /**
   * @brief 检查信号是否有效
   */
  bool is_valid() const {
    return type != SignalType::NONE && volume > 0;
  }

  /**
   * @brief 转换为字符串
   */
  std::string to_string() const {
    std::string type_str;
    switch (type) {
      case SignalType::OPEN_LONG:
        type_str = "OPEN_LONG";
        break;
      case SignalType::CLOSE_LONG:
        type_str = "CLOSE_LONG";
        break;
      default:
        type_str = "NONE";
    }
    return symbol + " " + type_str + " " + std::to_string(volume);
  }
};

}  // namespace strategy
}  // namespace quant
