/**
 * @file order.hpp
 * @brief 订单结构定义
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#pragma once

#include "quant/common/types.hpp"

namespace quant {
namespace order {

/**
 * @brief 订单结构
 */
struct Order {
  OrderId order_id;                 ///< 订单 ID
  Symbol symbol;                    ///< 股票代码
  Direction direction;              ///< 买卖方向
  OrderType type;                   ///< 订单类型
  Price price;                      ///< 价格（分）
  Volume volume;                    ///< 数量（股）
  Volume filled_volume;             ///< 已成交数量
  OrderStatus status;               ///< 订单状态
  Timestamp create_time;            ///< 创建时间
  Timestamp update_time;            ///< 更新时间
  std::string strategy_id;          ///< 策略 ID
  std::string error_msg;            ///< 错误信息

  /**
   * @brief 构造函数
   */
  Order()
      : order_id(0),
        direction(Direction::BUY),
        type(OrderType::LIMIT),
        price(0),
        volume(0),
        filled_volume(0),
        status(OrderStatus::PENDING),
        create_time(now()),
        update_time(now()) {}

  /**
   * @brief 检查订单是否可以成交
   */
  bool is_fillable() const {
    return status == OrderStatus::SUBMITTED ||
           status == OrderStatus::PARTIAL;
  }

  /**
   * @brief 获取剩余数量
   */
  Volume remaining_volume() const {
    return volume - filled_volume;
  }

  /**
   * @brief 检查订单是否已完成（成交或取消）
   */
  bool is_finished() const {
    return status == OrderStatus::FILLED ||
           status == OrderStatus::CANCELLED ||
           status == OrderStatus::REJECTED;
  }

  /**
   * @brief 转换为字符串
   */
  std::string to_string() const {
    return symbol + " " +
           (direction == Direction::BUY ? "BUY" : "SELL") + " " +
           std::to_string(volume) + "@" + std::to_string(fen_to_yuan(price));
  }
};

}  // namespace order
}  // namespace quant
