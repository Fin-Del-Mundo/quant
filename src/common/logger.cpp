/**
 * @file logger.cpp
 * @brief 日志系统实现
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#include "quant/common/logger.hpp"
#include <filesystem>

namespace quant {
namespace common {

void Logger::init(const std::string& program_name,
                  const std::string& log_dir,
                  LogLevel level) {
  // 创建日志目录
  std::filesystem::create_directories(log_dir);

  // 初始化 glog
  google::InitGoogleLogging(program_name.c_str());

  // 设置日志输出目录
  FLAGS_log_dir = log_dir;

  // 设置日志级别
  set_level(level);

  // 同时输出到 stderr
  FLAGS_alsologtostderr = true;

  // 设置日志文件大小上限（MB）
  FLAGS_max_log_size = 100;

  // 保留最近 7 天的日志
  FLAGS_logbufsecs = 0;  // 实时刷新

  LOG(INFO) << "Logger initialized: " << program_name;
}

void Logger::shutdown() {
  google::ShutdownGoogleLogging();
}

void Logger::set_level(LogLevel level) {
  switch (level) {
    case LogLevel::DEBUG:
    case LogLevel::INFO:
      FLAGS_minloglevel = google::GLOG_INFO;
      break;
    case LogLevel::WARNING:
      FLAGS_minloglevel = google::GLOG_WARNING;
      break;
    case LogLevel::ERROR:
      FLAGS_minloglevel = google::GLOG_ERROR;
      break;
    case LogLevel::FATAL:
      FLAGS_minloglevel = google::GLOG_FATAL;
      break;
  }
}

}  // namespace common
}  // namespace quant
