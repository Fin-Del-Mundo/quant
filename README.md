# A 股量化交易系统 (my_quant)

基于 C++20 实现的高性能 A 股量化交易系统，兼顾实时性与性能。

## 特性

- **低延迟**：事件驱动 + 多线程架构，无锁队列，微秒级数据处理
- **A 股规则**：完整支持 T+1、涨跌停、交易时间等 A 股交易规则
- **模块化设计**：行情数据、策略引擎、订单管理、风控、回测等模块独立
- **可扩展**：支持自定义行情数据源、交易接口、策略和风控规则
- **数据持久化**：集成 InfluxDB 时序数据库

## 技术栈

- C++20
- CMake 3.20+
- Conan2（依赖管理）
- glog（日志）
- libevent（事件驱动）
- InfluxDB（数据存储）

## 快速开始

### 编译

```bash
# 安装依赖
cd my_quant
mkdir build && cd build
conan install .. --build=missing -s build_type=Release

# 编译
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

### 运行示例

```bash
# 自定义数据接收器示例
./examples/custom_receiver_demo

# 回测示例
./examples/backtest_demo

# 实时交易示例
./examples/live_trading
```

### 运行测试

```bash
cd build
ctest --output-on-failure
```

## 架构

```
行情数据源 → MarketDataReceiver → LockFreeQueue → MarketDataHandler
                                                          ↓
                                                    StrategyEngine
                                                          ↓
                                                    RiskManager
                                                          ↓
                                                    OrderManager
                                                          ↓
                                                    TradeGateway
```

## 模块说明

- **common**：通用组件（类型定义、日志、配置、线程池、无锁队列等）
- **market_data**：行情数据接收和处理
- **strategy**：策略引擎框架
- **order**：订单管理和持仓管理（支持 T+1）
- **risk**：风控系统（涨跌停、持仓限制、交易时间等）
- **backtest**：回测引擎
- **storage**：数据持久化（InfluxDB）

## 自定义扩展

### 实现自定义行情数据源

继承 `MarketDataReceiver` 接口：

```cpp
class MyReceiver : public quant::market_data::MarketDataReceiver {
  void start() override { /* 启动数据接收 */ }
  void stop() override { /* 停止数据接收 */ }
  void subscribe(const Symbol& symbol) override { /* 订阅股票 */ }
};
```

### 实现自定义策略

继承 `StrategyInterface` 接口：

```cpp
class MyStrategy : public quant::strategy::StrategyInterface {
  void on_tick(const TickData& tick) override {
    // 处理行情数据，生成交易信号
  }
};
```

### 实现自定义风控规则

继承 `RiskRule` 接口：

```cpp
class MyRiskRule : public quant::risk::RiskRule {
  bool check(const Order& order) override {
    // 检查订单是否符合风控要求
    return true;
  }
};
```

## 配置

配置文件位于 `config/` 目录：

- `system.json`：系统配置（线程数、日志级别等）
- `strategies.json`：策略配置
- `risk.json`：风控配置

## 性能优化

- 无锁队列（避免锁竞争）
- 内存池（减少内存分配）
- 缓存行对齐（避免伪共享）
- CPU 亲和性（减少上下文切换）
- 零拷贝（使用智能指针传递大对象）

## 许可证

MIT License

## 贡献

欢迎提交 Issue 和 Pull Request！
