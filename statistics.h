#ifndef STATISTICS_H
#define STATISTICS_H

#include "data_types.h"
#include <vector>
#include <cmath>

namespace backtester {

// 统计计算模块 - 纯静态方法，无状态
class Statistics {
public:
    // 计算最大回撤
    // 参数：equity_curve - 权益曲线
    // 返回：最大回撤率（负数，如-0.2表示20%回撤）
    static double max_drawdown(const std::vector<double>& equity_curve);
    
    // 计算夏普比率
    // 参数：equity_curve - 权益曲线，risk_free_rate - 年化无风险利率（默认0.03）
    // 返回：夏普比率
    static double sharpe_ratio(const std::vector<double>& equity_curve, 
                               double risk_free_rate = 0.03);
    
    // 计算胜率
    // 参数：trades - 交易列表
    // 返回：胜率（0-1之间）
    static double win_rate(const std::vector<Trade>& trades);
    
    // 计算盈亏比
    static double profit_factor(const std::vector<Trade>& trades);
    
    // 计算年化收益率
    // 参数：total_return - 总收益率，days - 实际交易天数
    static double annualized_return(double total_return, int days);
    
    // 计算年化波动率
    static double annualized_volatility(const std::vector<double>& equity_curve);
    
    // 计算卡尔玛比率（收益/最大回撤）
    static double calmar_ratio(const std::vector<double>& equity_curve, 
                               double total_return,
                               int days);
    
    // 完整计算所有指标，填充BacktestResult
    static void calculate_all(BacktestResult& result, int trading_days);
    
    // 计算组合统计
    static void calculate_portfolio_stats(PortfolioResult& portfolio);

private:
    // 计算日收益率序列
    static std::vector<double> daily_returns(const std::vector<double>& equity_curve);
    
    // 计算平均值
    static double mean(const std::vector<double>& values);
    
    // 计算标准差
    static double standard_deviation(const std::vector<double>& values, double mean_val);
    
    // 计算方差
    static double variance(const std::vector<double>& values, double mean_val);
};

} // namespace backtester

#endif // STATISTICS_H
