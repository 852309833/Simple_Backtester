#include "strategy.h"
#include <numeric>
#include <sstream>
#include <stdexcept>

namespace backtester {

// 双均线交叉策略构造函数
MovingAverageCross::MovingAverageCross(int fast_period, int slow_period) 
    : fast_period_(fast_period), slow_period_(slow_period) {
    if (fast_period <= 0 || slow_period <= 0) {
        throw std::invalid_argument("均线周期必须为正数");
    }
    if (fast_period >= slow_period) {
        throw std::invalid_argument("快线周期必须小于慢线周期");
    }
}

// 生成交易信号
Signal MovingAverageCross::signal(const std::vector<Bar>& data, size_t index) const {
    // 检查数据是否足够
    if (index < static_cast<size_t>(slow_period_)) {
        return Signal::NONE;
    }
    
    // 计算当前均线值
    double fast_ma_current = calculate_sma(data, index, fast_period_);
    double slow_ma_current = calculate_sma(data, index, slow_period_);
    
    // 计算前一天的均线值
    double fast_ma_prev = calculate_sma(data, index - 1, fast_period_);
    double slow_ma_prev = calculate_sma(data, index - 1, slow_period_);
    
    // 金叉：快线上穿慢线（前一天快线在慢线下方或相等，当天在上方）
    if (fast_ma_prev <= slow_ma_prev && fast_ma_current > slow_ma_current) {
        return Signal::BUY;
    }
    
    // 死叉：快线下穿慢线（前一天快线在慢线上方或相等，当天在下方）
    if (fast_ma_prev >= slow_ma_prev && fast_ma_current < slow_ma_current) {
        return Signal::SELL;
    }
    
    return Signal::NONE;
}

// 获取策略名称
std::string MovingAverageCross::name() const {
    std::ostringstream oss;
    oss << "MA_" << fast_period_ << "_" << slow_period_;
    return oss.str();
}

// 获取快线值
double MovingAverageCross::get_fast_ma(const std::vector<Bar>& data, size_t index) const {
    if (index < static_cast<size_t>(fast_period_)) {
        return 0.0;
    }
    return calculate_sma(data, index, fast_period_);
}

// 获取慢线值
double MovingAverageCross::get_slow_ma(const std::vector<Bar>& data, size_t index) const {
    if (index < static_cast<size_t>(slow_period_)) {
        return 0.0;
    }
    return calculate_sma(data, index, slow_period_);
}

// 计算简单移动平均 - 使用STL算法
double MovingAverageCross::calculate_sma(const std::vector<Bar>& data, size_t index, int period) const {
    if (index + 1 < static_cast<size_t>(period)) {
        return 0.0;
    }
    
    // 使用STL accumulate计算滑动窗口和
    double sum = std::accumulate(
        data.begin() + static_cast<std::ptrdiff_t>(index - period + 1),
        data.begin() + static_cast<std::ptrdiff_t>(index + 1),
        0.0,
        [](double acc, const Bar& bar) { return acc + bar.close; }
    );
    
    return sum / period;
}

// ==================== StrategyFactory 实现 ====================

std::unique_ptr<Strategy> StrategyFactory::create_ma_cross(int fast_period, int slow_period) {
    return std::make_unique<MovingAverageCross>(fast_period, slow_period);
}

} // namespace backtester
