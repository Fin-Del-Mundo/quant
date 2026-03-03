/**
 * @file logger.hpp
 * @brief 日志系统封装（基于 glog）
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#pragma once

#include <glog/logging.h>
#include <string>

namespace quant {
namespace common {

/**
 * @brief 日志级别
 */
enum class LogLevel {
  DEBUG = 0,
  INFO = 1,
  WARNING = 2,
  ERROR = 3,
  FATAL = 4
};

/**
 * @brief 日志管理器
 */
class Logger {
 public:
  /**
   * @brief 初始化日志系统
   * @param program_name 程序名称
   * @param log_dir 日志目录
   * @param level 日志级别
   */
  static void init(const std::string& program_name,
                   const std::string& log_dir = "./logs",
                   LogLevel level = LogLevel::INFO);

  /**
   * @brief 关闭日志系统
   */
  static void shutdown();

  /**
   * @brief 设置日志级别
   */
  static void set_level(LogLevel level);

 private:
  Logger() = delete;
  ~Logger() = delete;
};

}  // namespace common
}  // namespace quant

// 便捷宏定义
#define LOG_DEBUG LOG(INFO)
#define LOG_INFO LOG(INFO)
#define LOG_WARN LOG(WARNING)
#define LOG_ERROR LOG(ERROR)
#define LOG_FATAL LOG(FATAL)
