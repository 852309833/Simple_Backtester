#include "statistics.h"
#include <numeric>
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace backtester {

// 计算最大回撤
double Statistics::max_drawdown(const std::vector<double>& equity_curve) {
    if (equity_curve.size() < 2) {
        return 0.0;
    }
    
    double max_dd = 0.0;
    double peak = equity_curve[0];
    
    // 单次遍历计算最大回撤
    for (size_t i = 1; i < equity_curve.size(); ++i) {
        if (equity_curve[i] > peak) {
            peak = equity_curve[i];
        }
        
        double drawdown = (equity_curve[i] - peak) / peak;
        if (drawdown < max_dd) {
            max_dd = drawdown;
        }
    }
    
    return max_dd;  // 返回负数，如 -0.2 表示 20% 回撤
}

// 计算夏普比率
double Statistics::sharpe_ratio(const std::vector<double>& equity_curve, 
                                 double risk_free_rate) {
    if (equity_curve.size() < 2) {
        return 0.0;
    }
    
    // 计算日收益率
    std::vector<double> returns = daily_returns(equity_curve);
    if (returns.empty()) {
        return 0.0;
    }
    
    // 计算日收益率均值和标准差
    double mean_return = mean(returns);
    double std_return = standard_deviation(returns, mean_return);
    
    if (std_return == 0.0) {
        return 0.0;
    }
    
    // 年化处理（假设252个交易日）
    double annual_return = mean_return * 252.0;
    double annual_std = std_return * std::sqrt(252.0);
    double annual_risk_free = risk_free_rate;
    
    return (annual_return - annual_risk_free) / annual_std;
}

// 计算胜率
double Statistics::win_rate(const std::vector<Trade>& trades) {
    if (trades.empty()) {
        return 0.0;
    }
    
    // 统计盈利交易次数
    int wins = static_cast<int>(std::count_if(trades.begin(), trades.end(),
        [](const Trade& trade) {
            // 只统计平仓交易（卖出）
            return trade.direction == Direction::SELL && trade.pnl > 0;
        }));
    
    // 统计总平仓交易次数
    int total_close = static_cast<int>(std::count_if(trades.begin(), trades.end(),
        [](const Trade& trade) {
            return trade.direction == Direction::SELL;
        }));
    
    if (total_close == 0) {
        return 0.0;
    }
    
    return static_cast<double>(wins) / total_close;
}

// 计算盈亏比
double Statistics::profit_factor(const std::vector<Trade>& trades) {
    if (trades.empty()) {
        return 0.0;
    }
    
    // 计算总盈利
    double gross_profit = std::accumulate(trades.begin(), trades.end(), 0.0,
        [](double sum, const Trade& trade) {
            return sum + (trade.direction == Direction::SELL && trade.pnl > 0 ? trade.pnl : 0.0);
        });
    
    // 计算总亏损（绝对值）
    double gross_loss = std::abs(std::accumulate(trades.begin(), trades.end(), 0.0,
        [](double sum, const Trade& trade) {
            return sum + (trade.direction == Direction::SELL && trade.pnl < 0 ? trade.pnl : 0.0);
        }));
    
    if (gross_loss == 0.0) {
        return gross_profit > 0 ? std::numeric_limits<double>::infinity() : 0.0;
    }
    
    return gross_profit / gross_loss;
}

// 计算年化收益率
double Statistics::annualized_return(double total_return, int days) {
    if (days <= 0) {
        return 0.0;
    }
    
    // 几何年化： (1 + R)^(252/days) - 1
    double years = static_cast<double>(days) / 252.0;
    if (years == 0.0) {
        return 0.0;
    }
    
    return std::pow(1.0 + total_return, 1.0 / years) - 1.0;
}

// 计算年化波动率
double Statistics::annualized_volatility(const std::vector<double>& equity_curve) {
    if (equity_curve.size() < 2) {
        return 0.0;
    }
    
    std::vector<double> returns = daily_returns(equity_curve);
    if (returns.size() < 2) {
        return 0.0;
    }
    
    double mean_return = mean(returns);
    double std_return = standard_deviation(returns, mean_return);
    
    // 年化：乘以sqrt(252)
    return std_return * std::sqrt(252.0);
}

// 计算卡尔玛比率
double Statistics::calmar_ratio(const std::vector<double>& equity_curve, 
                                 double total_return,
                                 int days) {
    double mdd = max_drawdown(equity_curve);
    if (mdd >= 0.0 || days <= 0) {
        return 0.0;
    }
    
    double annual_ret = annualized_return(total_return, days);
    return annual_ret / std::abs(mdd);
}

// 完整计算所有指标
void Statistics::calculate_all(BacktestResult& result, int trading_days) {
    // 计算总收益
    if (!result.equity_curve.empty()) {
        result.total_return = (result.equity_curve.back() - result.initial_capital) 
                              / result.initial_capital;
    }
    
    // 计算年化收益
    result.annualized_return = annualized_return(result.total_return, trading_days);
    
    // 计算最大回撤
    result.max_drawdown = max_drawdown(result.equity_curve);
    
    // 计算夏普比率
    result.sharpe_ratio = sharpe_ratio(result.equity_curve);
    
    // 计算胜率和盈亏比
    result.win_rate = win_rate(result.trades);
    result.profit_factor = profit_factor(result.trades);
    
    // 统计盈利交易次数
    result.winning_trades = static_cast<int>(std::count_if(result.trades.begin(), result.trades.end(),
        [](const Trade& trade) {
            return trade.direction == Direction::SELL && trade.pnl > 0;
        }));
}

// 计算组合统计
void Statistics::calculate_portfolio_stats(PortfolioResult& portfolio) {
    if (portfolio.results.empty()) {
        return;
    }
    
    // 计算平均收益
    double total_return_sum = std::accumulate(portfolio.results.begin(), portfolio.results.end(), 0.0,
        [](double sum, const BacktestResult& r) { return sum + r.total_return; });
    
    portfolio.portfolio_total_return = total_return_sum / portfolio.results.size();
    
    // 计算平均夏普比率
    double sharpe_sum = std::accumulate(portfolio.results.begin(), portfolio.results.end(), 0.0,
        [](double sum, const BacktestResult& r) { return sum + r.sharpe_ratio; });
    
    portfolio.portfolio_sharpe = sharpe_sum / portfolio.results.size();
}

// ==================== 私有辅助方法 ====================

// 计算日收益率序列
std::vector<double> Statistics::daily_returns(const std::vector<double>& equity_curve) {
    std::vector<double> returns;
    if (equity_curve.size() < 2) {
        return returns;
    }
    
    returns.reserve(equity_curve.size() - 1);
    
    // 使用STL adjacent_difference计算收益率
    std::vector<double> diff(equity_curve.size());
    std::adjacent_difference(equity_curve.begin(), equity_curve.end(), diff.begin());
    
    for (size_t i = 1; i < equity_curve.size(); ++i) {
        if (equity_curve[i - 1] != 0.0) {
            returns.push_back(diff[i] / equity_curve[i - 1]);
        } else {
            returns.push_back(0.0);
        }
    }
    
    return returns;
}

// 计算平均值
double Statistics::mean(const std::vector<double>& values) {
    if (values.empty()) {
        return 0.0;
    }
    
    return std::accumulate(values.begin(), values.end(), 0.0) / values.size();
}

// 计算标准差
double Statistics::standard_deviation(const std::vector<double>& values, double mean_val) {
    if (values.size() < 2) {
        return 0.0;
    }
    
    double var = variance(values, mean_val);
    return std::sqrt(var);
}

// 计算方差
double Statistics::variance(const std::vector<double>& values, double mean_val) {
    if (values.size() < 2) {
        return 0.0;
    }
    
    double sum_squared_diff = std::accumulate(values.begin(), values.end(), 0.0,
        [mean_val](double sum, double val) {
            double diff = val - mean_val;
            return sum + diff * diff;
        });
    
    return sum_squared_diff / (values.size() - 1);  // 样本方差（无偏估计）
}

} // namespace backtester
