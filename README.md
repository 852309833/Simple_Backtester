# SimpleBacktester - 双均线交叉策略回测器

一个纯 C++17 实现、命令行驱动的金融回测工具，用于验证经典的双均线交叉策略。

## 项目特点

- **纯 C++17 实现**：充分利用现代 C++ 特性
- **RAII 资源管理**：自动资源管理，异常安全
- **智能指针所有权**：明确表达对象所有权关系
- **STL 算法实战**：广泛使用 `<algorithm>` 和 `<numeric>`
- **移动语义**：避免不必要的数据拷贝
- **多态策略架构**：易于扩展新策略

## C++ 核心练习点

| 模块 | 练习重点 |
|------|---------|
| `csv_reader` | RAII、三/五法则、移动语义、异常安全 |
| `strategy` | 多态、虚析构、纯虚函数、继承 |
| `backtester` | 智能指针 (`unique_ptr`)、移动语义、值语义 |
| `statistics` | STL 算法 (`accumulate`, `adjacent_difference`, `minmax_element`) |
| `ascii_chart` | 值语义、纯函数、算法、字符串处理 |
| `report_generator` | 策略模式、多态、流 IO、RAII |

## 项目结构

```
simple_backtester/
├── main.cpp                 # 程序入口，命令行参数解析
├── data_types.h             # 核心数据结构（Bar, Trade, BacktestResult）
├── csv_reader.h/.cpp        # CSV 文件读取器（智能列名匹配）
├── strategy.h/.cpp          # 策略抽象基类 + 均线交叉实现
├── backtester.h/.cpp        # 回测引擎
├── statistics.h/.cpp        # 绩效指标计算
├── ascii_chart.h/.cpp       # ASCII 权益曲线渲染
├── report_generator.h/.cpp  # Markdown/HTML 报告生成
├── CMakeLists.txt           # CMake 构建配置
├── stock_data/              # 示例 CSV 数据文件
│   ├── sample_stock_A.csv
│   ├── sample_stock_B.csv
│   └── 000001.SZ.csv
└── README.md                # 本文件
```

## 编译要求

- **编译器**：支持 C++17 的编译器（GCC 7+, Clang 5+, MSVC 2017+）
- **构建工具**：CMake 3.14 或更高版本
- **操作系统**：Windows、Linux、macOS

## 构建方法

### 使用 CMake（推荐）

```bash
# 创建构建目录
mkdir build && cd build

# 配置
cmake ..

# 编译
cmake --build .

# 或 Linux/macOS 上使用 make
make -j4
```

### Windows MSVC

```powershell
mkdir build
cd build
cmake .. -G "Visual Studio 17 2022"
cmake --build . --config Release
```

## 使用方法

### 基本用法

```bash
./SimpleBacktester <数据目录> <快线周期> <慢线周期> <初始资金> [选项]
```

### 参数说明

| 参数 | 说明 | 示例 |
|-----|------|------|
| `数据目录` | CSV 数据文件所在目录 | `E:\data` 或 `./stock_data` |
| `快线周期` | 快速移动平均线周期 | `5` |
| `慢线周期` | 慢速移动平均线周期 | `20` |
| `初始资金` | 每只股票的初始资金 | `100000` |

### 选项

| 选项 | 说明 |
|-----|------|
| `--format <格式>` | 报告格式：`markdown` 或 `html`（默认：markdown） |
| `--output <路径>` | 输出文件路径（默认：`report.md`） |
| `--help` | 显示帮助信息 |

### 示例

```bash
# 基本回测（Markdown 报告）
./SimpleBacktester ./stock_data 5 20 100000

# 生成 HTML 报告
./SimpleBacktester ./stock_data 5 20 100000 --format html --output result.html

# 使用不同的均线周期
./SimpleBacktester ./stock_data 10 30 50000 --format markdown --output ma10_30_report.md
```

## CSV 数据格式

程序支持智能列名匹配，可以自动识别以下常见列名：

| 数据项 | 支持的列名 |
|-------|-----------|
| 日期 | `date`, `Date`, `DATE`, `datetime`, `trade_date`, `时间`, `日期` |
| 开盘价 | `open`, `Open`, `OPEN`, `开盘价`, `开盘` |
| 最高价 | `high`, `High`, `HIGH`, `最高价`, `最高` |
| 最低价 | `low`, `Low`, `LOW`, `最低价`, `最低` |
| 收盘价 | `close`, `Close`, `CLOSE`, `收盘价`, `收盘`, `Adj Close` |
| 成交量 | `volume`, `Volume`, `VOLUME`, `成交量`, `成交` |

### 示例 CSV 格式

```csv
Date,Open,High,Low,Close,Volume
2023-01-03,100.0,105.0,98.0,102.5,1000000
2023-01-04,102.5,108.0,101.0,106.0,1200000
2023-01-05,106.0,110.0,104.0,108.5,1100000
```

或使用中文列名：

```csv
日期,开盘价,最高价,最低价,收盘价,成交量
2023-01-03,50.0,52.0,49.0,51.0,500000
2023-01-04,51.0,54.0,50.0,53.5,600000
```

## 策略说明

### 双均线交叉策略

**买入信号（金叉）**：当快速移动平均线上穿慢速移动平均线时买入  
**卖出信号（死叉）**：当快速移动平均线下穿慢速移动平均线时卖出

**交易规则**：
- 全仓进出，忽略手续费和滑点
- 预热期（慢线周期）内不产生信号
- 多头策略，不支持做空

## 绩效指标

程序计算以下绩效指标：

| 指标 | 说明 |
|-----|------|
| 总收益率 | 最终权益与初始资金的比值 |
| 年化收益率 | 根据实际交易天数年化计算 |
| 最大回撤 | 从峰值到谷底的最大跌幅 |
| 夏普比率 | 年化超额收益与年化波动率的比值 |
| 胜率 | 盈利交易次数占比 |
| 盈亏比 | 平均盈利 / 平均亏损 |

## 报告输出

程序生成包含以下内容的报告：

- **基本信息**：股票代码、回测区间、均线周期等
- **绩效摘要**：关键指标的表格展示
- **权益曲线**：ASCII 艺术风格的权益曲线图
- **交易明细**：完整的买入/卖出记录

## 设计亮点

1. **RAII 文件管理**：`CsvReader` 自动管理文件句柄
2. **智能指针策略**：`Backtester` 独占 `Strategy` 所有权
3. **STL 算法**：Statistics 模块完全使用算法而非裸循环
4. **策略模式**：ReportFormatter 支持多格式输出
5. **移动语义**：大容器转移所有权避免拷贝
6. **异常安全**：构造函数验证参数，失败抛出异常

## 扩展指南

### 添加新策略

1. 继承 `Strategy` 基类
2. 实现 `signal()`、`name()`、`warmup_period()` 方法
3. 在 `StrategyFactory` 中添加创建方法

### 添加新报告格式

1. 继承 `ReportFormatter` 接口
2. 实现格式化方法
3. 在 `ReportGenerator` 中添加支持

## 许可证

MIT License

## 作者

C++ 练习项目 - SimpleBacktester
