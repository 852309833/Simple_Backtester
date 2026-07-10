#ifndef BACKTESTER_H
#define BACKTESTER_H

#include "data_types.h"
#include "strategy.h"
#include <memory>
#include <string>

namespace backtester {

// 回测引擎
class Backtester {
public:
    // 构造函数
    // 使用移动语义转移数据所有权和策略所有权
    Backtester(double initial_capital, 
               std::vector<Bar> data,
               std::unique_ptr<Strategy> strategy,
               std::string symbol = "Unknown");
    
    // 禁用拷贝
    Backtester(const Backtester&) = delete;
    Backtester& operator=(const Backtester&) = delete;
    
    // 允许移动
    Backtester(Backtester&&) noexcept = default;
    Backtester& operator=(Backtester&&) noexcept = default;
    
    // 析构函数
    ~Backtester() = default;
    
    // 执行回测
    BacktestResult run();
    
    // 设置手续费率（默认0，即忽略手续费）
    void set_commission_rate(double rate) { commission_rate_ = rate; }
    
    // 设置是否允许做空（默认false）
    void set_allow_short(bool allow) { allow_short_ = allow; }

private:
    double initial_capital_;              // 初始资金
    std::vector<Bar> data_;               // 历史数据（拥有所有权）
    std::unique_ptr<Strategy> strategy_;   // 策略（独占所有权）
    std::string symbol_;                   // 股票代码
    
    // 回测参数
    double commission_rate_ = 0.0;         // 手续费率
    bool allow_short_ = false;             // 是否允许做空
    
    // 回测状态
    struct Position {
        bool has_position = false;          // 是否持仓
        int shares = 0;                     // 持仓股数
        double entry_price = 0.0;           // 入场价格
        double entry_value = 0.0;           // 入场资金
    };
    
    // 执行单笔交易
    Trade execute_trade(const Bar& bar, Direction direction, double current_equity);
    
    // 计算当前权益
    double calculate_equity(const Bar& bar, const Position& pos) const;
};

// 多股票回测组合器
class PortfolioBacktester {
public:
    // 添加单个回测任务
    void add_backtest(std::string data_file, 
                      int fast_period, 
                      int slow_period,
                      double initial_capital);
    
    // 批量回测（扫描目录中的所有CSV）
    static PortfolioResult run_directory(const std::string& data_dir,
                                          int fast_period,
                                          int slow_period,
                                          double initial_capital_per_stock);

private:
    struct BacktestTask {
        std::string data_file;
        int fast_period;
        int slow_period;
        double initial_capital;
    };
    
    std::vector<BacktestTask> tasks_;
};

} // namespace backtester

#endif // BACKTESTER_H
