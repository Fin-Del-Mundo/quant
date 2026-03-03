cmake_minimum_required(VERSION 3.20)
project(my_quant VERSION 0.1.0 LANGUAGES CXX)

# C++ 标准
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 编译选项
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -march=native")
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -O0 -fsanitize=address")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -DNDEBUG")

# 包含目录
include_directories(${CMAKE_SOURCE_DIR}/include)

# 查找依赖包
find_package(glog REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(Libevent REQUIRED)
find_package(GTest REQUIRED)
find_package(CURL REQUIRED)

# 启用测试
enable_testing()

# 子目录
add_subdirectory(src/common)
add_subdirectory(src/market_data)
add_subdirectory(src/strategy)
add_subdirectory(src/order)
add_subdirectory(src/risk)
add_subdirectory(src/backtest)
add_subdirectory(src/storage)
add_subdirectory(examples)
add_subdirectory(tests)

# 安装
install(DIRECTORY include/ DESTINATION include)
