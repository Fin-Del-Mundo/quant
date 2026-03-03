/**
 * @file csv_data_receiver.cpp
 * @brief CSV 文件数据接收器实现
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#include "quant/market_data/csv_data_receiver.hpp"
#include "quant/common/logger.hpp"
#include <algorithm>
#include <iomanip>

namespace quant {
namespace market_data {

CsvDataReceiver::CsvDataReceiver(const std::string& csv_file,
                                 std::shared_ptr<MarketDataHandler> handler,
                                 double replay_speed)
    : csv_file_(csv_file),
      handler_(handler),
      replay_speed_(replay_speed),
      running_(false),
      current_index_(0) {
  LOG_INFO << "CsvDataReceiver created: " << csv_file;
}

CsvDataReceiver::~CsvDataReceiver() {
  stop();
}

void CsvDataReceiver::start() {
  if (running_.exchange(true)) {
    LOG_WARN << "CsvDataReceiver already running";
    return;
  }

  LOG_INFO << "CsvDataReceiver starting...";

  // 加载 CSV 文件
  if (!load_csv()) {
    LOG_ERROR << "Failed to load CSV file: " << csv_file_;
    running_ = false;
    return;
  }

  LOG_INFO << "Loaded " << ticks_.size() << " ticks from CSV";

  // 启动回放线程
  replay_thread_ = std::thread(&CsvDataReceiver::replay_thread, this);
}

void CsvDataReceiver::stop() {
  if (!running_.exchange(false)) {
    return;
  }

  LOG_INFO << "CsvDataReceiver stopping...";

  if (replay_thread_.joinable()) {
    replay_thread_.join();
  }

  LOG_INFO << "CsvDataReceiver stopped";
}

void CsvDataReceiver::subscribe(const Symbol& symbol) {
  subscribed_symbols_.insert(symbol);
  LOG_INFO << "Subscribed to: " << symbol;
}

void CsvDataReceiver::unsubscribe(const Symbol& symbol) {
  subscribed_symbols_.erase(symbol);
  LOG_INFO << "Unsubscribed from: " << symbol;
}

bool CsvDataReceiver::load_csv() {
  std::ifstream file(csv_file_);
  if (!file.is_open()) {
    LOG_ERROR << "Cannot open CSV file: " << csv_file_;
    return false;
  }

  std::string line;
  // 跳过表头
  if (!std::getline(file, line)) {
    LOG_ERROR << "Empty CSV file";
    return false;
  }

  // 读取数据行
  while (std::getline(file, line)) {
    if (line.empty() || line[0] == '#') {
      continue;  // 跳过空行和注释
    }

    TickData tick;
    if (parse_line(line, tick)) {
      ticks_.push_back(tick);
    }
  }

  // 按时间戳排序
  std::sort(ticks_.begin(), ticks_.end(),
            [](const TickData& a, const TickData& b) {
              return a.timestamp < b.timestamp;
            });

  return !ticks_.empty();
}

bool CsvDataReceiver::parse_line(const std::string& line, TickData& tick) {
  std::istringstream ss(line);
  std::string field;
  std::vector<std::string> fields;

  // 分割 CSV 字段
  while (std::getline(ss, field, ',')) {
    fields.push_back(field);
  }

  // 至少需要 15 个字段
  if (fields.size() < 15) {
    LOG_WARN << "Invalid CSV line (too few fields): " << line;
    return false;
  }

  try {
    tick.symbol = fields[0];
    tick.timestamp = parse_timestamp(fields[1]);
    tick.last_price = std::stoll(fields[2]);
    tick.volume = std::stoll(fields[3]);
    tick.turnover = std::stoll(fields[4]);

    // 五档行情（简化版，只解析买一卖一）
    tick.bid_prices[0] = std::stoll(fields[5]);
    tick.bid_volumes[0] = std::stoll(fields[6]);
    tick.ask_prices[0] = std::stoll(fields[7]);
    tick.ask_volumes[0] = std::stoll(fields[8]);

    // 其他档位设为 0
    for (int i = 1; i < 5; ++i) {
      tick.bid_prices[i] = 0;
      tick.bid_volumes[i] = 0;
      tick.ask_prices[i] = 0;
      tick.ask_volumes[i] = 0;
    }

    tick.open_price = std::stoll(fields[9]);
    tick.high_price = std::stoll(fields[10]);
    tick.low_price = std::stoll(fields[11]);
    tick.pre_close = std::stoll(fields[12]);
    tick.upper_limit = std::stoll(fields[13]);
    tick.lower_limit = std::stoll(fields[14]);

    return true;
  } catch (const std::exception& e) {
    LOG_WARN << "Failed to parse CSV line: " << e.what();
    return false;
  }
}

void CsvDataReceiver::replay_thread() {
  LOG_INFO << "CSV replay thread started";

  Timestamp last_tick_time;
  bool first_tick = true;

  for (size_t i = 0; i < ticks_.size() && running_; ++i) {
    const auto& tick = ticks_[i];

    // 检查是否订阅了该股票
    if (!subscribed_symbols_.empty() &&
        subscribed_symbols_.find(tick.symbol) == subscribed_symbols_.end()) {
      continue;
    }

    // 模拟真实时间间隔
    if (!first_tick && replay_speed_ > 0) {
      auto time_diff = std::chrono::duration_cast<std::chrono::microseconds>(
          tick.timestamp - last_tick_time);

      // 根据回放速度调整延迟
      auto delay = std::chrono::duration_cast<std::chrono::microseconds>(
          time_diff / replay_speed_);

      if (delay.count() > 0) {
        std::this_thread::sleep_for(delay);
      }
    }

    // 推送 Tick 数据
    if (!handler_->push_tick(tick)) {
      LOG_WARN << "Failed to push tick (queue full): " << tick.symbol;
    }

    last_tick_time = tick.timestamp;
    first_tick = false;
    current_index_ = i;
  }

  LOG_INFO << "CSV replay thread completed. Replayed " << current_index_ + 1 << " ticks";
}

Timestamp CsvDataReceiver::parse_timestamp(const std::string& time_str) {
  // 解析格式：2026-03-03 09:30:00
  std::tm tm = {};
  std::istringstream ss(time_str);
  ss >> std::get_time(&tm, "%Y-%m-%d %H:%M:%S");

  auto time_point = std::chrono::system_clock::from_time_t(std::mktime(&tm));
  return std::chrono::time_point_cast<std::chrono::microseconds>(time_point);
}

}  // namespace market_data
}  // namespace quant
