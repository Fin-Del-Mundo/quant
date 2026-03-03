# 历史数据下载和管理指南

## 快速开始

### 1. 安装 Python 依赖

```bash
cd /home/ubuntu/Documents/my_git/my_quant/scripts
pip install -r requirements.txt
```

### 2. 下载数据（使用 AKShare - 免费）

```bash
# 下载单只股票的日线数据
python download_data.py \
  --symbols 600000.SH \
  --start 2024-01-01 \
  --end 2024-12-31 \
  --type daily

# 下载多只股票
python download_data.py \
  --symbols 600000.SH 000001.SZ 600519.SH \
  --start 2024-01-01 \
  --end 2024-12-31 \
  --type daily \
  --output ../data
```

### 3. 验证数据

```bash
# 验证数据格式
python data_manager.py --validate ../data/ticks_*.csv

# 查看统计信息
python data_manager.py --stats ../data/ticks_*.csv
```

### 4. 运行回测

```bash
cd ../build
source Release/generators/conanrun.sh
./examples/csv_replay_demo ../data/ticks_600000SH_20240101_20241231.csv
```

---

## 数据源对比

### AKShare（推荐新手）

**优点**：
- ✅ 完全免费，无需注册
- ✅ 安装简单：`pip install akshare`
- ✅ 数据丰富：股票、基金、期货、期权等
- ✅ 更新及时

**缺点**：
- ⚠️ 分钟级数据可能不稳定
- ⚠️ 请求频率有限制

**使用示例**：
```bash
python download_data.py \
  --symbols 600000.SH 000001.SZ \
  --start 2024-01-01 \
  --end 2024-12-31 \
  --type daily
```

### Tushare（推荐进阶）

**优点**：
- ✅ 数据质量高，专业级
- ✅ 支持分钟级数据
- ✅ 提供财务数据、指标等
- ✅ API 稳定

**缺点**：
- ⚠️ 需要注册获取 token
- ⚠️ 高级功能需要积分

**注册地址**：https://tushare.pro/register

**使用示例**：
```bash
python download_data_tushare.py \
  --token YOUR_TOKEN \
  --symbols 600000.SH 000001.SZ \
  --start 20240101 \
  --end 20241231 \
  --type daily
```

---

## 数据格式说明

### CSV 格式

```csv
symbol,timestamp,last_price,volume,turnover,bid1_price,bid1_volume,ask1_price,ask1_volume,open,high,low,pre_close,upper_limit,lower_limit
600000.SH,2024-01-02 09:30:00,1050,100000,105000000,1049,50000,1051,48000,1045,1055,1040,1000,1100,900
```

### 字段说明

| 字段 | 类型 | 单位 | 说明 |
|------|------|------|------|
| symbol | string | - | 股票代码（如 600000.SH） |
| timestamp | string | - | 时间戳（YYYY-MM-DD HH:MM:SS） |
| last_price | int | 分 | 最新价（1050 = 10.50元） |
| volume | int | 股 | 成交量 |
| turnover | int | 分 | 成交额 |
| bid1_price | int | 分 | 买一价 |
| bid1_volume | int | 股 | 买一量 |
| ask1_price | int | 分 | 卖一价 |
| ask1_volume | int | 股 | 卖一量 |
| open | int | 分 | 开盘价 |
| high | int | 分 | 最高价 |
| low | int | 分 | 最低价 |
| pre_close | int | 分 | 昨收价 |
| upper_limit | int | 分 | 涨停价 |
| lower_limit | int | 分 | 跌停价 |

**重要**：价格单位为分（整数），避免浮点误差

---

## 常用操作

### 1. 下载热门股票数据

```bash
# 下载沪深300成分股（示例）
python download_data.py \
  --symbols 600000.SH 600519.SH 000001.SZ 000002.SZ \
  --start 2024-01-01 \
  --end 2024-12-31 \
  --type daily
```

### 2. 合并多个数据文件

```bash
python data_manager.py \
  --merge ../data/ticks_*.csv \
  --output ../data/merged_ticks.csv
```

### 3. 按股票分割数据

```bash
python data_manager.py \
  --split ../data/merged_ticks.csv \
  --output ../data/by_symbol/
```

### 4. 数据质量检查

```bash
# 验证格式
python data_manager.py --validate ../data/ticks.csv

# 查看统计
python data_manager.py --stats ../data/ticks.csv
```

---

## 数据下载最佳实践

### 1. 分批下载

避免一次下载过多数据，建议：
- 每次下载 1-3 只股票
- 时间跨度不超过 1 年
- 请求间隔 1-2 秒

```bash
# 好的做法
python download_data.py --symbols 600000.SH --start 2024-01-01 --end 2024-12-31

# 避免
python download_data.py --symbols 600000.SH 600001.SH ... (100只股票)
```

### 2. 数据存储

建议的目录结构：
```
my_quant/
├── data/
│   ├── daily/              # 日线数据
│   │   ├── 2024/
│   │   │   ├── 600000_SH.csv
│   │   │   └── 000001_SZ.csv
│   │   └── 2023/
│   ├── minute/             # 分钟数据
│   └── merged/             # 合并数据
```

### 3. 数据更新

```bash
# 每日更新脚本
#!/bin/bash
TODAY=$(date +%Y-%m-%d)
python download_data.py \
  --symbols 600000.SH 000001.SZ \
  --start $TODAY \
  --end $TODAY \
  --output ../data/daily/$(date +%Y)
```

---

## 故障排除

### 问题 1：下载失败

**原因**：网络问题或请求过快

**解决**：
```bash
# 增加重试次数
# 减慢请求速度（修改脚本中的 time.sleep()）
```

### 问题 2：数据格式错误

**原因**：API 返回格式变化

**解决**：
```bash
# 验证数据
python data_manager.py --validate ../data/ticks.csv

# 查看原始数据
head -20 ../data/ticks.csv
```

### 问题 3：Tushare 积分不足

**原因**：分钟数据需要较高积分

**解决**：
- 使用日线数据（无需积分）
- 完成 Tushare 任务获取积分
- 或使用 AKShare 替代

---

## 数据源推荐

### 免费数据源

1. **AKShare**（推荐）
   - 网站：https://akshare.akfamily.xyz/
   - 特点：完全免费，数据丰富

2. **Tushare 免费版**
   - 网站：https://tushare.pro/
   - 特点：日线数据免费

3. **新浪财经**
   - API：http://hq.sinajs.cn/
   - 特点：实时数据，但不稳定

### 付费数据源

1. **Tushare Pro**
   - 价格：根据积分等级
   - 特点：分钟数据、财务数据

2. **聚宽**
   - 价格：按需付费
   - 特点：数据质量高，API 完善

3. **米筐**
   - 价格：按需付费
   - 特点：支持回测平台

---

## 示例：``bash
# 1. 安装依赖
pip install -r requirements.txt

# 2. 下载数据
python download_data.py \
  --symbols 600000.SH 000001.SZ \
  --start 2024-01-01 \
  --end 2024-12-31 \
  --output ../data

# 3. 验证数据
python data_manager.py --validate ../data/ticks_*.csv

# 4. 查看统计
python data_manager.py --stats ../data/ticks_*.csv

# 5. 运行回测
cd ../build
source Release/generators/conanrun.sh
./examples/csv_replay_demo ../data/ticks_600000SH_000001SZ_20240101_20241231.csv

# 6. 分析结果
# 查看日志输出，分析策略表现
```

---

## 下一步

1. **开发策略**：基于下载的数据开发交易策略
2. **回测优化**：调整策略参数，优化收益
3. **实时接入**：对接实时数据源
4. **实盘测试**：小资金测试策略

---

## 相关文档

- [市场数据接入指南](market_data_guide.md)
- [CSV 接收器使用](market_data_completed.md)
- [项目 README](../README.md)
