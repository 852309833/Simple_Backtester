#ifndef STRATEGY_H
#define STRATEGY_H

#include "data_types.h"
#include <vector>
#include <memory>

namespace backtester {

// 策略抽象基类
class Strategy {
public:
    // 虚析构函数（必须！）
    virtual ~Strategy() = default;
    
    // 生成交易信号
    // 参数：data - 历史数据，index - 当前索引
    // 返回：1 (买入), -1 (卖出), 0 (持有)
    virtual Signal signal(const std::vector<Bar>& data, size_t index) const = 0;
    
    // 获取策略名称
    virtual std::string name() const = 0;
    
    // 预热所需数据量（策略需要多少数据才能开始产生信号）
    virtual size_t warmup_period() const = 0;
};

// 双均线交叉策略
class MovingAverageCross : public Strategy {
public:
    // 构造函数
    MovingAverageCross(int fast_period, int slow_period);
    
    // 生成交易信号
    Signal signal(const std::vector<Bar>& data, size_t index) const override;
    
    // 获取策略名称
    std::string name() const override;
    
    // 预热所需数据量
    size_t warmup_period() const override { return slow_period_; }
    
    // 获取均线值（用于调试和报告）
    double get_fast_ma(const std::vector<Bar>& data, size_t index) const;
    double get_slow_ma(const std::vector<Bar>& data, size_t index) const;

private:
    int fast_period_;   // 快速均线周期
    int slow_period_;   // 慢速均线周期
    
    // 计算简单移动平均
    double calculate_sma(const std::vector<Bar>& data, size_t index, int period) const;
};

// 策略工厂
class StrategyFactory {
public:
    // 创建双均线策略
    static std::unique_ptr<Strategy> create_ma_cross(int fast_period, int slow_period);
};

} // namespace backtester

#endif // STRATEGY_H
