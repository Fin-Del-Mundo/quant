/**
 * @file config.hpp
 * @brief 配置管理（基于 JSON）
 * @author my_quant
 * @version v0.1.0
 * @copyright Copyright (c) 2026
 */

#pragma once

#include <nlohmann/json.hpp>
#include <string>
#include <mutex>

namespace quant {
namespace common {

/**
 * @brief 配置管理器（单例模式）
 */
class Config {
 public:
  /**
   * @brief 获取单例实例
   */
  static Config& instance();

  /**
   * @brief 从文件加载配置
   * @param file_path 配置文件路径
   * @return 是否加载成功
   */
  bool load(const std::string& file_path);

  /**
   * @brief 获取配置值
   * @tparam T 值类型
   * @param key 配置键（支持嵌套，如 "system.thread_num"）
   * @param default_value 默认值
   * @return 配置值
   */
  template<typename T>
  T get(const std::string& key, const T& default_value) const;

  /**
   * @brief 设置配置值
   * @tparam T 值类型
   * @param key 配置键
   * @param value 配置值
   */
  template<typename T>
  void set(const std::string& key, const T& value);

  /**
   * @brief 保存配置到文件
   * @param file_path 配置文件路径
   * @return 是否保存成功
   */
  bool save(const std::string& file_path) const;

  /**
   * @brief 获取原始 JSON 对象
   */
  const nlohmann::json& raw() const { return config_; }

 private:
  Config() = default;
  ~Config() = default;
  Config(const Config&) = delete;
  Config& operator=(const Config&) = delete;

  nlohmann::json config_;
  mutable std::mutex mutex_;
};

// 模板实现
template<typename T>
T Config::get(const std::string& key, const T& default_value) const {
  std::lock_guard<std::mutex> lock(mutex_);

  try {
    // 支持嵌套键，如 "system.thread_num"
    nlohmann::json::json_pointer ptr("/" + key);
    // 将 '.' 替换为 '/'
    std::string json_path = "/" + key;
    size_t pos = 0;
    while ((pos = json_path.find('.', pos)) != std::string::npos) {
      json_path[pos] = '/';
      pos++;
    }

    if (config_.contains(nlohmann::json::json_pointer(json_path))) {
      return config_[nlohmann::json::json_pointer(json_path)].get<T>();
    }
  } catch (const std::exception&) {
    // 解析失败，返回默认值
  }

  return default_value;
}

template<typename T>
void Config::set(const std::string& key, const T& value) {
  std::lock_guard<std::mutex> lock(mutex_);

  // 支持嵌套键
  std::string json_path = "/" + key;
  size_t pos = 0;
  while ((pos = json_path.find('.', pos)) != std::string::npos) {
    json_path[pos] = '/';
    pos++;
  }

  config_[nlohmann::json::json_pointer(json_path)] = value;
}

}  // namespace common
}  // namespace quant
