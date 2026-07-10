#ifndef DATA_TYPES_H
#define DATA_TYPES_H

#include <string>
#include <vector>

namespace backtester {

enum class Direction {
    BUY,
    SELL,
    HOLD
};

enum class Signal {
    BUY,
    SELL,
    NONE
};

struct Bar {
    std::string date;
    double open = 0.0;
    double high = 0.0;
    double low = 0.0;
    double close = 0.0;
    double volume = 0.0;
};

struct Trade {
    Direction direction = Direction::HOLD;
    std::string date;
    double price = 0.0;
    int shares = 0;
    double pnl = 0.0;
    double commission = 0.0;

    Trade() = default;

    Trade(Direction dir, std::string dt, double pr, int sh, double pnl_val, double comm)
        : direction(dir),
          date(std::move(dt)),
          price(pr),
          shares(sh),
          pnl(pnl_val),
          commission(comm) {}
};

struct BacktestResult {
    std::string symbol;
    int fast_period = 0;
    int slow_period = 0;
    double initial_capital = 0.0;
    int total_trades = 0;
    int winning_trades = 0;
    double total_return = 0.0;
    double annualized_return = 0.0;
    double max_drawdown = 0.0;
    double sharpe_ratio = 0.0;
    double win_rate = 0.0;
    double profit_factor = 0.0;
    std::vector<Bar> bars;
    std::vector<double> equity_curve;
    std::vector<Trade> trades;
};

struct PortfolioResult {
    std::vector<BacktestResult> results;
    int total_trades_all = 0;
    double portfolio_total_return = 0.0;
    double portfolio_sharpe = 0.0;
};

} // namespace backtester

#endif // DATA_TYPES_H
