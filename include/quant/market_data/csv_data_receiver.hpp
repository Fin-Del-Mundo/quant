/**
 * @file csv_data_receiver.hpp
 * @brief CSV 文件数据接收器（用于回测和测试）
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#pragma once

#include "quant/market_data/market_data_receiver.hpp"
#include "quant/market_data/market_data_handler.hpp"
#include <fstream>
#include <sstream>
#include <thread>
#include <atomic>
#include <chrono>
#include <vector>
#include <unordered_set>

namespace quant {
namespace market_data {

/**
 * @brief CSV 文件数据接收器
 *
 * CSV 格式：
 * symbol,timestamp,last_price,volume,turnover,bid1_price,bid1_volume,ask1_price,ask1_volume,
 * open,high,low,pre_close,upper_limit,lower_limit
 *
 * 示例：
 * 600000.SH,2026-03-03 09:30:00,1050,1000000,10500000000,1049,50000,1051,48000,
 * 1045,1055,1040,1000,1100,900
 */
class CsvDataReceiver : public MarketDataReceiver {
 public:
  /**
   * @brief 构造函数
   * @param csv_file CSV 文件路径
   * @param handler 行情处理器
   * @param replay_speed 回放速度（1.0 = 实时，2.0 = 2倍速，0 = 最快）
   */
  explicit CsvDataReceiver(const std::string& csv_file,
                          std::shared_ptr<MarketDataHandler> handler,
                          double replay_speed = 1.0);

  ~CsvDataReceiver() override;

  void start() override;
  void stop() override;
  void subscribe(const Symbol& symbol) override;
  void unsubscribe(const Symbol& symbol) override;

  /**
   * @brief 设置回放速度
   * @param speed 速度倍数（0 = 最快）
   */
  void set_replay_speed(double speed) { replay_speed_ = speed; }

  /**
   * @brief 获取已加载的 Tick 数量
   */
  size_t loaded_ticks() const { return ticks_.size(); }

  /**
   * @brief 检查是否正在运行
   */
  bool is_running() const { return running_.load(); }

 private:
  /**
   * @brief 加载 CSV 文件
   */
  bool load_csv();

  /**
   * @brief 解析 CSV 行
   */
  bool parse_line(const std::string& line, TickData& tick);

  /**
   * @brief 回放线程
   */
  void replay_thread();

  /**
   * @brief 解析时间戳
   */
  Timestamp parse_timestamp(const std::string& time_str);

  std::string csv_file_;
  std::shared_ptr<MarketDataHandler> handler_;
  double replay_speed_;
  std::vector<TickData> ticks_;
  std::unordered_set<Symbol> subscribed_symbols_;
  std::thread replay_thread_;
  std::atomic<bool> running_;
  size_t current_index_;
};

}  // namespace market_data
}  // namespace quant
