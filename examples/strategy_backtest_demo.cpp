/**
 * @file strategy_backtest_demo.cpp
 * @brief 策略回测示例程序
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#include "quant/common/config.hpp"
#include "quant/common/logger.hpp"
#include "quant/market_data/csv_data_receiver.hpp"
#include "quant/market_data/market_data_handler.hpp"
#include "quant/strategy/ma_cross_strategy.hpp"
#include "quant/strategy/strategy_engine.hpp"
#include <chrono>
#include <csignal>
#include <iostream>
#include <thread>

using namespace quant;

// 全局变量用于信号处理
std::atomic<bool> g_running{true};

void signal_handler(int signal) {
  if (signal == SIGINT || signal == SIGTERM) {
    LOG_INFO << "Received signal " << signal << ", shutting down...";
    g_running = false;
  }
}

/**
 * @brief 回测统计信息
 */
struct BacktestStats {
  size_t total_ticks = 0;
  size_t total_signals = 0;
  size_t buy_signals = 0;
  size_t sell_signals = 0;
  std::chrono::microseconds total_duration{0};

  void print() const {
    std::cout << "\n";
    std::cout << "========================================\n";
    std::cout << "回测统计\n";
    std::cout << "========================================\n";
    std::cout << "总 Tick 数: " << total_ticks << "\n";
    std::cout << "总信号数: " << total_signals << "\n";
    std::cout << "  买入信号: " << buy_signals << "\n";
    std::cout << "  卖出信号: " << sell_signals << "\n";
    std::cout << "总耗时: " << total_duration.count() / 1000.0 << " ms\n";
    if (total_ticks > 0) {
      std::cout << "平均延迟: " << total_duration.count() / total_ticks << " μs/tick\n";
    }
    std::cout << "========================================\n";
  }
};

int main(int argc, char* argv[]) {
  // 初始化日志
  google::InitGoogleLogging(argv[0]);
  FLAGS_logtostderr = 1;
  FLAGS_colorlogtostderr = 1;

  // 注册信号处理d::signal(SIGINT, signal_handler);
  std::signal(SIGTERM, signal_handler);

  // 解析命令行参数
  if (argc < 2) {
    std::cerr << "Usage: " << argv[0] << " <csv_file> [replay_speed]\n";
    std::cerr << "Example: " << argv[0] << " ../data/mock_ticks.csv 10.0\n";
    return 1;
  }

  std::string csv_file = argv[1];
  double replay_speed = (argc >= 3) ? std::stod(argv[2]) : 0.0;  // 0 = 最快速度

  std::cout << "========================================\n";
  std::cout << "策略回测示例程序\n";
  std::cout << "========================================\n";
  std::cout << "CSV 文件: " << csv_file << "\n";
  std::cout << "回放速度: " << (replay_speed > 0 ? std::to_string(replay_speed) + "x" : "最快") << "\n";
  std::cout << "========================================\n\n";

  BacktestStats stats;
  auto start_time = std::chrono::steady_clock::now();

  try {
    // 创建行情处理器
    auto handler = std::make_shared<market_data::MarketDataHandler>();

    // 创建策略引擎
    auto strategy_engine = std::make_shared<strategy::StrategyEngine>(handler);

    // 创建双均线交叉策略
    // 策略 1: 600000.SH，短期5周期，长期20周期
    auto strategy1 = std::make_shared<strategy::MaCrossStrategy>(
        "MA_Cross_600000", "600000.SH", 5, 20, 10000);
    strategy_engine->add_strategy(strategy1);

    // 策略 2: 000001.SZ，短期10周期，长期30周期
    auto strategy2 = std::make_shared<strategy::MaCrossStrategy>(
        "MA_Cross_000001", "000001.SZ", 10, 30, 10000);
    strategy_engine->add_strategy(strategy2);

    // 策略 3: 600519.SH，短期5周期，长期15周期
    auto strategy3 = std::make_shared<strategy::MaCrossStrategy>(
        "MA_Cross_600519", "600519.SH", 5, 15, 100);  // 茅台单位小
    strategy_engine->add_strategy(strategy3);

    // 启动策略引擎
    strategy_engine->start();

    // 创建 CSV 数据接收器
    auto receiver = std::make_unique<market_data::CsvDataReceiver>(
        csv_file, handler, replay_speed);

    // 订阅股票
    receiver->subscribe("600000.SH");
    receiver->subscribe("000001.SZ");
    receiver->subscribe("600519.SH");

    // 启动行情处理器
    handler->start();

    // 启动数据接收器
    LOG_INFO << "Starting data replay...";
    receiver->start();

    // 定期收集信号
    while (g_running && receiver->is_running()) {
      std::this_thread::sleep_for(std::chrono::milliseconds(100));

      // 收集策略信号
      auto signals = strategy_engine->collect_signals();
      for (const auto& signal : signals) {
        stats.total_signals++;
        if (signal.type == SignalType::OPEN_LONG) {
          stats.buy_signals++;
        } else if (signal.type == SignalType::CLOSE_LONG) {
          stats.sell_signals++;
        }

        std::cout << "📊 Signal: " << signal.to_string()
                  << " | Confidence: " << signal.confidence
                  << " | Strategy: " << signal.strategy_id << "\n";
      }

      // 更新统计
      stats.total_ticks = handler->get_tick_count();
    }

    // 等待数据回放完成
    if (receiver->is_running()) {
      LOG_INFO << "Waiting for data replay to complete...";
      std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    // 停止所有组件
    LOG_INFO << "Stopping components...";
    receiver->stop();
    strategy_engine->stop();
    handler->stop();

    // 最后一次收集信号
    auto final_signals = strategy_engine->collect_signals();
    for (const auto& signal : final_signals) {
      stats.total_signals++;
      if (signal.type == SignalType::OPEN_LONG) {
        stats.buy_signals++;
      } else if (signal.type == SignalType::CLOSE_LONG) {
        stats.sell_signals++;
      }
      std::cout << "📊 Signal: " << signal.to_string()
                << " | Confidence: " << signal.confidence
                << " | Strategy: " << signal.strategy_id << "\n";
    }

    auto end_time = std::chrono::steady_clock::now();
    stats.total_duration = std::chrono::duration_cast<std::chrono::microseconds>(
        end_time - start_time);

    // 打印统计信息
    stats.print();

    LOG_INFO << "Backtest completed successfully";

  } catch (const std::exception& e) {
    LOG_ERROR << "Error: " << e.what();
    return 1;
  }

  google::ShutdownGoogleLogging();
  return 0;
}
