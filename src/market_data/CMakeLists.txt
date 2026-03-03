# Market Data 模块
add_library(quant_market_data SHARED
  market_data_handler.cpp
  csv_data_receiver.cpp
)

target_link_libraries(quant_market_data
  PUBLIC
    quant_common
    glog::glog
)

target_include_directories(quant_market_data
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

install(TARGETS quant_market_data
  LIBRARY DESTINATION lib
  ARCHIVE DESTINATION lib
)
