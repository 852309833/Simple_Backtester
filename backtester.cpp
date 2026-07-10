#include "backtester.h"
#include "csv_reader.h"
#include <numeric>
#include <iostream>
#include <iomanip>

namespace backtester {

// 构造函数
Backtester::Backtester(double initial_capital,
                       std::vector<Bar> data,
                       std::unique_ptr<Strategy> strategy,
                       std::string symbol)
    : initial_capital_(initial_capital),
      data_(std::move(data)),
      strategy_(std::move(strategy)),
      symbol_(std::move(symbol)) {
    
    if (initial_capital_ <= 0) {
        throw std::invalid_argument("初始资金必须大于0");
    }
    if (data_.empty()) {
        throw std::invalid_argument("数据不能为空");
    }
    if (!strategy_) {
        throw std::invalid_argument("策略不能为空");
    }
}

// 执行回测
BacktestResult Backtester::run() {
    BacktestResult result;
    result.initial_capital = initial_capital_;
    result.fast_period = strategy_->warmup_period();  // 这里应该是fast，简化处理
    result.slow_period = strategy_->warmup_period();
    result.symbol = symbol_;
    result.bars = data_;
    
    Position pos;
    double current_equity = initial_capital_;
    double max_equity = initial_capital_;
    
    // 预热期后的起始索引
    size_t start_idx = strategy_->warmup_period();
    
    // 遍历每个交易日
    for (size_t i = start_idx; i < data_.size(); ++i) {
        const Bar& bar = data_[i];
        
        // 记录每日权益
        result.equity_curve.push_back(current_equity);
        
        // 生成交易信号
        Signal sig = strategy_->signal(data_, i);
        
        // 执行交易逻辑
        if (sig == Signal::BUY && !pos.has_position) {
            // 金叉买入（全仓）
            Trade trade = execute_trade(bar, Direction::BUY, current_equity);
            if (trade.shares > 0) {
                pos.has_position = true;
                pos.shares = trade.shares;
                pos.entry_price = trade.price;
                pos.entry_value = current_equity;
                current_equity = 0;  // 全仓买入后现金为0
                result.trades.push_back(std::move(trade));
            }
        }
        else if (sig == Signal::SELL && pos.has_position) {
            // 死叉卖出（清仓）
            Trade trade = execute_trade(bar, Direction::SELL, current_equity);
            if (pos.shares > 0) {
                // 计算盈亏
                double sell_value = pos.shares * bar.close * (1.0 - commission_rate_);
                trade.pnl = sell_value - pos.entry_value;
                trade.shares = pos.shares;
                
                current_equity = sell_value;
                result.trades.push_back(std::move(trade));
                
                // 清空持仓
                pos.has_position = false;
                pos.shares = 0;
                pos.entry_price = 0.0;
                pos.entry_value = 0.0;
            }
        }
        else if (pos.has_position) {
            // 持仓中，更新当前权益（按收盘价估算）
            current_equity = pos.shares * bar.close;
        }
        
        // 更新最大权益（用于计算回撤）
        double total_equity = current_equity;
        if (pos.has_position) {
            total_equity = pos.shares * bar.close;
        }
        
        if (total_equity > max_equity) {
            max_equity = total_equity;
        }
    }
    
    // 如果最后还有持仓，按最后一天收盘价平仓
    if (pos.has_position && !data_.empty()) {
        const Bar& last_bar = data_.back();
        double sell_value = pos.shares * last_bar.close * (1.0 - commission_rate_);
        
        Trade last_trade(Direction::SELL, last_bar.date, last_bar.close, 
                        pos.shares, sell_value - pos.entry_value, 
                        pos.shares * last_bar.close * commission_rate_);
        result.trades.push_back(std::move(last_trade));
        
        current_equity = sell_value;
        result.equity_curve.push_back(current_equity);
    }
    
    // 填充回测统计字段
    result.total_trades = static_cast<int>(result.trades.size()) / 2;  // 买卖算一次完整交易
    
    // 计算总收益
    if (!result.equity_curve.empty()) {
        result.total_return = (result.equity_curve.back() - initial_capital_) / initial_capital_;
    }
    
    return result;
}

// 执行单笔交易
Trade Backtester::execute_trade(const Bar& bar, Direction direction, double current_equity) {
    Trade trade(direction, bar.date, bar.close, 0, 0.0, 0.0);
    
    if (direction == Direction::BUY) {
        // 计算可买入股数（全仓）
        double available_cash = current_equity * (1.0 - commission_rate_);
        int shares = static_cast<int>(available_cash / bar.close);
        
        if (shares > 0) {
            trade.shares = shares;
            trade.commission = shares * bar.close * commission_rate_;
        }
    }
    
    return trade;
}

// 计算当前权益
double Backtester::calculate_equity(const Bar& bar, const Position& pos) const {
    if (pos.has_position) {
        return pos.shares * bar.close;
    }
    return 0.0;  // 这里需要传入现金余额，简化处理
}

// ==================== PortfolioBacktester 实现 ====================

PortfolioResult PortfolioBacktester::run_directory(const std::string& data_dir,
                                                     int fast_period,
                                                     int slow_period,
                                                     double initial_capital_per_stock) {
    PortfolioResult portfolio;
    
    // 查找所有CSV文件
    std::vector<std::string> csv_files = CsvFileFinder::find_csv_files(data_dir);
    
    if (csv_files.empty()) {
        std::cerr << "警告：在目录 " << data_dir << " 中未找到CSV文件" << std::endl;
        return portfolio;
    }
    
    std::cout << "找到 " << csv_files.size() << " 个CSV文件，开始批量回测..." << std::endl;
    
    // 对每个文件执行回测
    for (const auto& filepath : csv_files) {
        try {
            std::cout << "回测: " << filepath << std::endl;
            
            // 读取数据
            CsvReader reader(filepath);
            std::vector<Bar> data = reader.read_all();
            
            if (data.size() < static_cast<size_t>(slow_period) * 2) {
                std::cerr << "  跳过：数据不足（需要至少 " << slow_period * 2 << " 条，实际 " 
                         << data.size() << " 条）" << std::endl;
                continue;
            }
            
            // 提取股票代码
            std::string symbol = CsvFileFinder::extract_symbol(filepath);
            
            // 创建策略
            auto strategy = StrategyFactory::create_ma_cross(fast_period, slow_period);
            
            // 执行回测
            Backtester backtester(initial_capital_per_stock, std::move(data), 
                                 std::move(strategy), symbol);
            BacktestResult result = backtester.run();
            result.fast_period = fast_period;
            result.slow_period = slow_period;
            
            portfolio.results.push_back(std::move(result));
            portfolio.total_trades_all += result.total_trades;
            
            std::cout << "  完成：" << result.total_trades << " 笔交易，收益 " 
                     << std::fixed << std::setprecision(2) << result.total_return * 100 << "%" << std::endl;
            
        } catch (const std::exception& e) {
            std::cerr << "  错误：" << e.what() << std::endl;
        }
    }
    
    // 计算组合总收益
    if (!portfolio.results.empty()) {
        double total_return_sum = 0.0;
        for (const auto& result : portfolio.results) {
            total_return_sum += result.total_return;
        }
        portfolio.portfolio_total_return = total_return_sum / portfolio.results.size();
    }
    
    std::cout << "\n批量回测完成！共处理 " << portfolio.results.size() << " 个股票" << std::endl;
    
    return portfolio;
}

} // namespace backtester
