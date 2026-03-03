/**
 * @file config.cpp
 * @brief 配置管理实现
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#include "quant/common/config.hpp"
#include <fstream>
#include <glog/logging.h>

namespace quant {
namespace common {

Config& Config::instance() {
  static Config instance;
  return instance;
}

bool Config::load(const std::string& file_path) {
  std::lock_guard<std::mutex> lock(mutex_);

  try {
    std::ifstream file(file_path);
    if (!file.is_open()) {
      LOG(ERROR) << "Failed to open config file: " << file_path;
      return false;
    }

    file >> config_;
    LOG(INFO) << "Config loaded from: " << file_path;
    return true;
  } catch (const std::exception& e) {
    LOG(ERROR) << "Failed to parse config file: " << e.what();
    return false;
  }
}

bool Config::save(const std::string& file_path) const {
  std::lock_guard<std::mutex> lock(mutex_);

  try {
    std::ofstream file(file_path);
    if (!file.is_open()) {
      LOG(ERROR) << "Failed to open config file for writing: " << file_path;
      return false;
    }

    file << config_.dump(2);  // 缩进 2 个空格
    LOG(INFO) << "Config saved to: " << file_path;
    return true;
  } catch (const std::exception& e) {
    LOG(ERROR) << "Failed to save config file: " << e.what();
    return false;
  }
}

}  // namespace common
}  // namespace quant
