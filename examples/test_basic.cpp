/**
 * @file test_basic.cpp
 * @brief 基础功能测试
 */

#include "quant/common/logger.hpp"
#include "quant/common/config.hpp"
#include "quant/common/types.hpp"
#include "quant/market_data/tick_data.hpp"
#include "quant/market_data/market_data_handler.hpp"
#include <iostream>

using namespace quant;

int main() {
  // 初始化日志
  common::Logger::init("test_basic");

  LOG_INFO << "=== Basic Test Started ===";

  // 测试配置加载
  auto& config = common::Config::instance();
  if (config.load("../config/system.json")) {
    int thread_num = config.get<int>("system.thread_num", 4);
    LOG_INFO << "Thread num: " << thread_num;
  }

  // 测试 Tick 数据
  market_data::TickData tick;
  tick.symbol = "600000.SH";
  tick.timestamp = now();
  tick.last_price = yuan_to_fen(10.50);
  tick.pre_close = yuan_to_fen(10.00);
  tick.upper_limit = yuan_to_fen(11.00);
  tick.lower_limit = yuan_to_fen(9.00);

  LOG_INFO << "Symbol: " << tick.symbol;
  LOG_INFO << "Last price: " << fen_to_yuan(tick.last_price) << " yuan";
  LOG_INFO << "Change: " << tick.change_percent() << "%";
  LOG_INFO << "Is upper limit: " << (tick.is_upper_limit() ? "Yes" : "No");

  // 测试行情处理器
  market_data::MarketDataHandler handler(1024);
  handler.register_callback("test", [](const market_data::TickData& t) {
    LOG_INFO << "Received tick: " << t.symbol << " @ " << fen_to_yuan(t.last_price);
  });

  handler.start();
  handler.push_tick(tick);

  std::this_thread::sleep_for(std::chrono::milliseconds(100));
  handler.stop();

  LOG_INFO << "Processed ticks: " << handler.processed_count();
  LOG_INFO << "=== Basic Test Completed ===";

  common::Logger::shutdown();
  return 0;
}
