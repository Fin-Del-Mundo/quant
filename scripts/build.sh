#!/bin/bash
# 构建脚本

set -e

# 颜色输出
GREEN='\033[0;32m'
RED='\033[0;31m'
NC='\033[0m' # No Color

echo -e "${GREEN}=== Building my_quant ===${NC}"

# 创建构建目录
mkdir -p build
cd build

# 安装依赖
echo -e "${GREEN}Installing dependencies...${NC}"
conan install .. --build=missing -s build_type=Release

# CMake 配置
echo -e "${GREEN}Configuring CMake...${NC}"
cmake .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=conan_toolchain.cmake

# 编译
echo -e "${GREEN}Building...${NC}"
make -j$(nproc)

echo -e "${GREEN}=== Build completed ===${NC}"
echo -e "${GREEN}Executables are in: build/examples/${NC}"
