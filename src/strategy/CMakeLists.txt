# Strategy module
add_library(strategy
    strategy_engine.cpp
    ma_cross_strategy.cpp
)

target_link_libraries(strategy
    PUBLIC
        common
        market_data
        order
        glog::glog
)

target_include_directories(strategy
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)
