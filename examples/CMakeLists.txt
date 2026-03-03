# Examples

# 基础测试
add_executable(test_basic test_basic.cpp)
target_link_libraries(test_basic
  quant_common
  quant_market_data
  glog::glog
)

# CSV 数据回放示例
add_executable(csv_replay_demo csv_replay_demo.cpp)
target_link_libraries(csv_replay_demo
  quant_common
  quant_market_data
  glog::glog
)

# 策略回测示例
add_executable(strategy_backtest_demo strategy_backtest_demo.cpp)
target_link_libraries(strategy_backtest_demo
  quant_common
  quant_market_data
  quant_order
  strategy
  glog::glog
)

install(TARGETS test_basic csv_replay_demo strategy_backtest_demo
  RUNTIME DESTINATION bin
)
