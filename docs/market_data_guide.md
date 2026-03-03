# 真实市场数据接入指南

## 已实现的数据接收器

### 1. CSV 文件接收器 ✅

**用途**：回测、测试、历史数据分析

**特性**：
- ✅ 从 CSV 文件读取历史 Tick 数据
- ✅ 支持可调节的回放速度（实时、快速、慢速）
- ✅ 支持多股票订阅
- ✅ 自动按时间戳排序
- ✅ 模拟真实时间间隔

**使用示例**：
```cpp
// 创建行情处理器
auto handler = std::make_shared<MarketDataHandler>(4096);
handler->register_callback("strategy", on_tick_callback);
handler->start();

// 创建 CSV 接收器
auto receiver = std::make_unique<CsvDataReceiver>(
    "data/ticks.csv",  // CSV 文件路径
    handler,
    1.0                // 回放速度（1.0 = 实时）
);

// 订阅股票
receiver->subscribe("600000.SH");
receiver->subscribe("000001.SZ");

// 启动回放
receiver->start();
```

**CSV 数据格式**：
```csv
symbol,timestamp,last_price,volume,turnover,bid1_price,bid1_volume,ask1_price,ask1_volume,open,high,low,pre_close,upper_limit,lower_limit
600000.SH,2026-03-03 09:30:00,1050,100000,105000000,1049,50000,1051,48000,1045,1055,1040,1000,1100,900
```

**价格单位**：分（例如 1050 = 10.50 元）

---

## 实时数据接入方案

### 方案 1：使用免费公开 API（推荐用于学习）

#### A. 新浪财经 API
```bash
# HTTP 接口（简单但有延迟）
curl "http://hq.sinajs.cn/list=sh600000,sz000001"
```

**实现方式**：
```cpp
// 使用 libcurl 定期轮询
class SinaHttpReceiver : public MarketDataReceiver {
  void poll_data() {
    // 每秒请求一次
    std::string url = "http://hq.sinajs.cn/list=" + symbols;
    // 使用 libcurl 获取数据
    // 解析响应并生成 TickData
  }
};
```

#### B. 东方财富 API
```bash
# WebSocket 接口（实时性更好）
ws://push2.eastmoney.com/api/qt/stock/get
```

### 方案 2：使用专业数据源（推荐用于实盘）

#### A. 上期所 CTP 接口
- **优点**：官方接口，数据准确，延迟低
- **缺点**：需要开户，有一定门槛
- **适用**：期货、股票期权

#### B. 券商接口
- **优点**：直连交易所，延迟最低
- **缺点**：需要券商授权
- **适用**：股票、基金

---

## 快速开始：使用 CSV 数据

### 1. 准备数据文件

创建 `data/my_ticks.csv`：
```csv
symbol,timestamp,last_price,volume,turnover,bid1_price,bid1_volume,ask1_price,ask1_volume,open,high,low,pre_close,upper_limit,lower_limit
600000.SH,2026-03-03 09:30:00,1050,100000,105000000,1049,50000,1051,48000,1045,1055,1040,1000,1100,900
600000.SH,2026-03-03 09:30:03,1052,150000,157800000,1051,45000,1053,42000,1045,1055,1040,1000,1100,900
```

### 2. 编译项目

```bash
cd /home/ubuntu/Documents/my_git/my_quant/build
source Release/generators/conanrun.sh
make -j$(nproc)
```

### 3. 运行示例

```bash
# 使用默认数据文件（实时回放）
./examples/csv_replay_demo

# 指定数据文件和回放速度
./examples/csv_replay_demo ../data/my_ticks.csv 2.0  # 2倍速
./examples/csv_replay_demo ../data/my_ticks.csv 0    # 最快速度
```

---

## 实现自定义数据接收器

### 示例：HTTP 轮询接收器

```cpp
#include "quant/market_data/market_data_receiver.hpp"
#include <curl/curl.h>

class HttpPollingReceiver : public MarketDataReceiver {
public:
  HttpPollingReceiver(const std::string& api_url,
                     std::shared_ptr<MarketDataHandler> handler)
      : api_url_(api_url), handler_(handler), running_(false) {}

  void start() override {
    running_ = true;
    poll_thread_ = std::thread(&HttpPollingReceiver::poll_loop, this);
  }

  void stop() override {
    running_ = false;
    if (poll_thread_.joinable()) {
      poll_thread_.join();
    }
  }

  void subscribe(const Symbol& symbol) override {
    subscribed_symbols_.insert(symbol);
  }

private:
  void poll_loop() {
    while (running_) {
      // 构建请求 URL
      std::string url = api_url_ + build_symbol_list();

      // 使用 libcurl 获取数据
      std::string response = fetch_data(url);

      // 解析响应
      auto ticks = parse_response(response);

      // 推送到处理器
      for (const auto& tick : ticks) {
        handler_->push_tick(tick);
      }

      // 等待下一次轮询（例如 1 秒）
      std::this_thread::sleep_for(std::chrono::seconds(1));
    }
  }

  std::string fetch_data(const std::string& url) {
    // 使用 libcurl 实现 HTTP GET
    // ...
  }

  std::vector<TickData> parse_response(const std::string& response) {
    // 解析 API 响应，转换为 TickData
    // ...
  }

  std::string api_url_;
  std::shared_ptr<MarketDataHandler> handler_;
  std::unordered_set<Symbol> subscribed_symbols_;
  std::thread poll_thread_;
  std::atomic<bool> running_;
};
```

---

## 数据源对比

| 数据源 | 实时性 | 成本 | 难度 | 适用场景 |
|--------|--------|------|------|----------|
| CSV 文件 | N/A | 免费 | ⭐ | 回测、测试 |
| 新浪财经 HTTP | 1-3秒延迟 | 免费 | ⭐⭐ | 学习、低频策略 |
| 东方财富 WebSocket | 500ms延迟 | 免费 | ⭐⭐⭐ | 学习、中频策略 |
| CTP 接口 | <100ms | 需开户 | ⭐⭐⭐⭐ | 期货实盘 |
| 券商接口 | <50ms | 需授权 | ⭐⭐⭐⭐⭐ | 股票实盘 |

---

## 下一步建议

1. **学习阶段**：使用 CSV 文件接收器进行回测和策略开发
2. **测试阶段**：实现 HTTP 轮询接收器，接入免费 API
3. **实盘阶段**：对接专业数据源（CTP、券商接口）

---

## 常见问题

### Q: 如何获取历史数据？
A: 可以从以下渠道获取：
- Tushare（免费，需注册）
- AKShare（免费，开源）
- 聚宽、米筐等量化平台
- 券商提供的历史数据

### Q: CSV 文件太大怎么办？
A: 可以：
- 分批加载数据
- 使用数据库（如 InfluxDB）存储
- 压缩数据文件

### Q: 如何提高实时性？
A:
- 使用 WebSocket 而不是 HTTP 轮询
- 减少数据处理环节
- 使用专业数据源
- 优化网络连接（专线、同城机房）

---

## 示例数据文件

项目已包含示例数据：`config/sample_ticks.csv`

包含 600000.SH（浦发银行）和 000001.SZ（平安银行）的模拟 Tick 数据。
