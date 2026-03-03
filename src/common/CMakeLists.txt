# Common 模块
add_library(quant_common SHARED
  logger.cpp
  config.cpp
  thread_pool.cpp
)

target_link_libraries(quant_common
  PUBLIC
    glog::glog
    nlohmann_json::nlohmann_json
)

target_include_directories(quant_common
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# 设置编译选项
target_compile_options(quant_common PRIVATE
  -Wall -Wextra -Wpedantic
)

install(TARGETS quant_common
  LIBRARY DESTINATION lib
  ARCHIVE DESTINATION lib
)
