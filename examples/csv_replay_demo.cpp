/**
 * @file csv_replay_demo.cpp
 * @brief CSV 数据回放示例
 */

#include "quant/common/logger.hpp"
#include "quant/common/config.hpp"
#include "quant/market_data/csv_data_receiver.hpp"
#include "quant/market_data/market_data_handler.hpp"
#include <iostream>
#include <iomanip>

using namespace quant;

// 统计信息
struct Statistics {
  std::atomic<size_t> tick_count{0};
  std::atomic<size_t> symbol_count{0};
  std::unordered_map<Symbol, size_t> symbol_ticks;
  std::mutex mutex;
};

Statistics stats;

// Tick 数据回调
void on_tick(const market_data::TickData& tick) {
  stats.tick_count++;

  // 统计每个股票的 Tick 数量
  {
    std::lock_guard<std::mutex> lock(stats.mutex);
    stats.symbol_ticks[tick.symbol]++;
  }

  // 打印 Tick 信息
  LOG_INFO << "Tick: " << tick.symbol
           << " | Price: " << fen_to_yuan(tick.last_price) << " yuan"
           << " | Volume: " << tick.volume
           << " | Change: " << std::fixed << std::setprecision(2)
           << tick.change_percent() << "%"
           << " | Bid1: " << fen_to_yuan(tick.bid_price())
           << " | Ask1: " << fen_to_yuan(tick.ask_price());
}

int main(int argc, char* argv[]) {
  // 初始化日志
  common::Logger::init("csv_replay_demo");

  LOG_INFO << "=== CSV Data Replay Demo ===";

  // 解析命令行参数
  std::string csv_file = "../config/sample_ticks.csv";
  double replay_speed = 1.0;  // 实时回放

  if (argc > 1) {
    csv_file = argv[1];
  }
  if (argc > 2) {
    replay_speed = std::stod(argv[2]);
  }

  LOG_INFO << "CSV file: " << csv_file;
  LOG_INFO << "Replay speed: " << replay_speed << "x";

  // 创建行情处理器
  auto handler = std::make_shared<market_data::MarketDataHandler>(4096);
  handler->register_callback("demo", on_tick);
  handler->start();

  // 创建 CSV 数据接收器
  auto receiver = std::make_unique<market_data::CsvDataReceiver>(
      csv_file, handler, replay_speed);

  // 订阅股票（如果不订阅，则接收所有股票）
  receiver->subscribe("600000.SH");
  receiver->subscribe("000001.SZ");

  // 启动数据接收
  receiver->start();

  LOG_INFO << "Data replay started. Press Ctrl+C to stop...";

  // 等待回放完成
  std::this_thread::sleep_for(std::chrono::seconds(30));

  // 停止接收
  receiver->stop();
  handler->stop();

  // 打印统计信息
  LOG_INFO << "=== Statistics ===";
  LOG_INFO << "Total ticks received: " << stats.tick_count;
  LOG_INFO << "Ticks processed by handler: " << handler->processed_count();

  {
    std::lock_guard<std::mutex> lock(stats.mutex);
    LOG_INFO << "Ticks by symbol:";
    for (const auto& [symbol, count] : stats.symbol_ticks) {
      LOG_INFO << "  " << symbol << ": " << count << " ticks";
    }
  }

  LOG_INFO << "=== Demo Completed ===";

  common::Logger::shutdown();
  return 0;
}
