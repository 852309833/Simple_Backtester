#include "report_generator.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <iostream>
#include <algorithm>

namespace backtester {

// ==================== MarkdownFormatter 实现 ====================

std::string MarkdownFormatter::format_report(const BacktestResult& result,
                                              const std::string& ascii_chart,
                                              const std::string& title) const {
    std::ostringstream oss;
    
    // 标题
    oss << "# " << title << std::endl << std::endl;
    
    // 基本信息
    oss << "## 基本信息" << std::endl << std::endl;
    oss << "- **股票代码**: " << result.symbol << std::endl;
    oss << "- **回测区间**: " << (result.bars.empty() ? "N/A" : 
                                    result.bars.front().date + " 至 " + result.bars.back().date) << std::endl;
    oss << "- **数据点数**: " << result.bars.size() << std::endl;
    oss << "- **快线周期**: " << result.fast_period << std::endl;
    oss << "- **慢线周期**: " << result.slow_period << std::endl;
    oss << "- **初始资金**: " << std::fixed << std::setprecision(2) << result.initial_capital << std::endl;
    oss << std::endl;
    
    // 绩效摘要
    oss << "## 绩效摘要" << std::endl << std::endl;
    oss << format_performance_table(result);
    oss << std::endl;
    
    // ASCII权益曲线
    oss << "## 权益曲线" << std::endl << std::endl;
    oss << "```" << std::endl;
    oss << ascii_chart;
    oss << "```" << std::endl << std::endl;
    
    // 交易明细
    oss << "## 交易明细" << std::endl << std::endl;
    oss << format_trades_table(result);
    oss << std::endl;
    
    // 页脚
    oss << "---" << std::endl;
    oss << "*由 SimpleBacktester 生成*" << std::endl;
    
    return oss.str();
}

std::string MarkdownFormatter::format_portfolio(const PortfolioResult& portfolio,
                                                const std::vector<std::string>& individual_charts) const {
    std::ostringstream oss;
    
    oss << "# 组合回测报告" << std::endl << std::endl;
    
    // 组合摘要
    oss << "## 组合绩效摘要" << std::endl << std::endl;
    oss << format_summary_table(portfolio);
    oss << std::endl;
    
    // 各股票权益曲线
    oss << "## 各股票权益曲线" << std::endl << std::endl;
    for (size_t i = 0; i < portfolio.results.size() && i < individual_charts.size(); ++i) {
        oss << "### " << portfolio.results[i].symbol << std::endl << std::endl;
        oss << "```" << std::endl;
        oss << individual_charts[i];
        oss << "```" << std::endl << std::endl;
    }
    
    // 页脚
    oss << "---" << std::endl;
    oss << "*由 SimpleBacktester 生成 | 共 " << portfolio.results.size() << " 只股票*" << std::endl;
    
    return oss.str();
}

std::string MarkdownFormatter::format_performance_table(const BacktestResult& result) const {
    std::ostringstream oss;
    
    oss << "| 指标 | 数值 |" << std::endl;
    oss << "|------|------|" << std::endl;
    oss << "| 总收益率 | " << std::fixed << std::setprecision(2) 
        << (result.total_return * 100) << "% |" << std::endl;
    oss << "| 年化收益率 | " << std::setprecision(2) 
        << (result.annualized_return * 100) << "% |" << std::endl;
    oss << "| 最大回撤 | " << std::setprecision(2) 
        << (result.max_drawdown * 100) << "% |" << std::endl;
    oss << "| 夏普比率 | " << std::setprecision(3) 
        << result.sharpe_ratio << " |" << std::endl;
    oss << "| 胜率 | " << std::setprecision(2) 
        << (result.win_rate * 100) << "% |" << std::endl;
    oss << "| 盈亏比 | " << std::setprecision(3) 
        << result.profit_factor << " |" << std::endl;
    oss << "| 总交易次数 | " << result.total_trades << " |" << std::endl;
    oss << "| 盈利次数 | " << result.winning_trades << " |" << std::endl;
    oss << "| 最终权益 | " << std::setprecision(2) 
        << (result.equity_curve.empty() ? 0.0 : result.equity_curve.back()) << " |" << std::endl;
    
    return oss.str();
}

std::string MarkdownFormatter::format_trades_table(const BacktestResult& result) const {
    std::ostringstream oss;
    
    if (result.trades.empty()) {
        return "*无交易记录*";
    }
    
    oss << "| 方向 | 日期 | 价格 | 股数 | 盈亏 |" << std::endl;
    oss << "|------|------|------|------|------|" << std::endl;
    
    for (const auto& trade : result.trades) {
        std::string dir_str = (trade.direction == Direction::BUY) ? "买入" : 
                              (trade.direction == Direction::SELL) ? "卖出" : "持有";
        
        oss << "| " << dir_str << " | " << trade.date << " | " 
            << std::fixed << std::setprecision(2) << trade.price << " | " 
            << trade.shares << " | ";
        
        if (trade.direction == Direction::SELL) {
            oss << std::setprecision(2) << trade.pnl;
        } else {
            oss << "-";
        }
        
        oss << " |" << std::endl;
    }
    
    return oss.str();
}

std::string MarkdownFormatter::format_summary_table(const PortfolioResult& portfolio) const {
    std::ostringstream oss;
    
    oss << "| 指标 | 数值 |" << std::endl;
    oss << "|------|------|" << std::endl;
    oss << "| 股票数量 | " << portfolio.results.size() << " |" << std::endl;
    oss << "| 平均收益率 | " << std::fixed << std::setprecision(2) 
        << (portfolio.portfolio_total_return * 100) << "% |" << std::endl;
    oss << "| 平均夏普比率 | " << std::setprecision(3) 
        << portfolio.portfolio_sharpe << " |" << std::endl;
    oss << "| 总交易次数 | " << portfolio.total_trades_all << " |" << std::endl;
    
    return oss.str();
}

// ==================== HtmlFormatter 实现 ====================

std::string HtmlFormatter::format_report(const BacktestResult& result,
                                         const std::string& ascii_chart,
                                         const std::string& title) const {
    std::ostringstream oss;
    
    oss << "<!DOCTYPE html>" << std::endl;
    oss << "<html>" << std::endl;
    oss << "<head>" << std::endl;
    oss << "    <meta charset=\"UTF-8\">" << std::endl;
    oss << "    <title>" << title << " - " << result.symbol << "</title>" << std::endl;
    oss << "    <style>" << std::endl;
    oss << generate_css();
    oss << "    </style>" << std::endl;
    oss << "</head>" << std::endl;
    oss << "<body>" << std::endl;
    
    // 容器
    oss << "<div class=\"container\">" << std::endl;
    
    // 标题
    oss << "<h1>" << title << "</h1>" << std::endl;
    
    // 基本信息
    oss << "<div class=\"section\">" << std::endl;
    oss << "<h2>基本信息</h2>" << std::endl;
    oss << "<div class=\"info-grid\">" << std::endl;
    oss << "    <div class=\"info-item\"><label>股票代码:</label><span>" << result.symbol << "</span></div>" << std::endl;
    oss << "    <div class=\"info-item\"><label>回测区间:</label><span>" 
        << (result.bars.empty() ? "N/A" : result.bars.front().date + " 至 " + result.bars.back().date) 
        << "</span></div>" << std::endl;
    oss << "    <div class=\"info-item\"><label>数据点数:</label><span>" << result.bars.size() << "</span></div>" << std::endl;
    oss << "    <div class=\"info-item\"><label>快线周期:</label><span>" << result.fast_period << "</span></div>" << std::endl;
    oss << "    <div class=\"info-item\"><label>慢线周期:</label><span>" << result.slow_period << "</span></div>" << std::endl;
    oss << "    <div class=\"info-item\"><label>初始资金:</label><span>" 
        << std::fixed << std::setprecision(2) << result.initial_capital << "</span></div>" << std::endl;
    oss << "</div>" << std::endl;
    oss << "</div>" << std::endl;
    
    // 绩效摘要
    oss << "<div class=\"section\">" << std::endl;
    oss << "<h2>绩效摘要</h2>" << std::endl;
    oss << format_performance_html(result);
    oss << "</div>" << std::endl;
    
    // 权益曲线
    oss << "<div class=\"section\">" << std::endl;
    oss << "<h2>权益曲线</h2>" << std::endl;
    oss << format_ascii_chart_html(ascii_chart);
    oss << "</div>" << std::endl;
    
    // 交易明细
    oss << "<div class=\"section\">" << std::endl;
    oss << "<h2>交易明细</h2>" << std::endl;
    oss << format_trades_html(result);
    oss << "</div>" << std::endl;
    
    // 页脚
    oss << "<div class=\"footer\">" << std::endl;
    oss << "<p>由 SimpleBacktester 生成</p>" << std::endl;
    oss << "</div>" << std::endl;
    
    oss << "</div>" << std::endl;  // container
    oss << "</body>" << std::endl;
    oss << "</html>" << std::endl;
    
    return oss.str();
}

std::string HtmlFormatter::format_portfolio(const PortfolioResult& portfolio,
                                            const std::vector<std::string>& individual_charts) const {
    std::ostringstream oss;
    
    oss << "<!DOCTYPE html>" << std::endl;
    oss << "<html>" << std::endl;
    oss << "<head>" << std::endl;
    oss << "    <meta charset=\"UTF-8\">" << std::endl;
    oss << "    <title>组合回测报告</title>" << std::endl;
    oss << "    <style>" << std::endl;
    oss << generate_css();
    oss << "    </style>" << std::endl;
    oss << "</head>" << std::endl;
    oss << "<body>" << std::endl;
    
    oss << "<div class=\"container\">" << std::endl;
    oss << "<h1>组合回测报告</h1>" << std::endl;
    
    // 组合摘要
    oss << "<div class=\"section\">" << std::endl;
    oss << "<h2>组合绩效摘要</h2>" << std::endl;
    oss << format_summary_html(portfolio);
    oss << "</div>" << std::endl;
    
    // 各股票权益曲线
    oss << "<div class=\"section\">" << std::endl;
    oss << "<h2>各股票权益曲线</h2>" << std::endl;
    for (size_t i = 0; i < portfolio.results.size() && i < individual_charts.size(); ++i) {
        oss << "<h3>" << portfolio.results[i].symbol << "</h3>" << std::endl;
        oss << "<pre class=\"chart\">" << individual_charts[i] << "</pre>" << std::endl;
    }
    oss << "</div>" << std::endl;
    
    // 页脚
    oss << "<div class=\"footer\">" << std::endl;
    oss << "<p>由 SimpleBacktester 生成 | 共 " << portfolio.results.size() << " 只股票</p>" << std::endl;
    oss << "</div>" << std::endl;
    
    oss << "</div>" << std::endl;
    oss << "</body>" << std::endl;
    oss << "</html>" << std::endl;
    
    return oss.str();
}

std::string HtmlFormatter::generate_css() const {
    return R"(
        body {
            font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, "Helvetica Neue", Arial, sans-serif;
            line-height: 1.6;
            color: #333;
            max-width: 1200px;
            margin: 0 auto;
            padding: 20px;
            background-color: #f5f5f5;
        }
        .container {
            background-color: white;
            padding: 30px;
            border-radius: 8px;
            box-shadow: 0 2px 4px rgba(0,0,0,0.1);
        }
        h1 {
            color: #2c3e50;
            border-bottom: 3px solid #3498db;
            padding-bottom: 10px;
        }
        h2 {
            color: #34495e;
            margin-top: 30px;
            border-left: 4px solid #3498db;
            padding-left: 15px;
        }
        h3 {
            color: #555;
            margin-top: 20px;
        }
        .section {
            margin-bottom: 30px;
        }
        .info-grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(250px, 1fr));
            gap: 15px;
        }
        .info-item {
            display: flex;
            justify-content: space-between;
            padding: 10px;
            background-color: #f8f9fa;
            border-radius: 4px;
        }
        .info-item label {
            font-weight: 600;
            color: #555;
        }
        table {
            width: 100%;
            border-collapse: collapse;
            margin-top: 15px;
        }
        th, td {
            padding: 12px;
            text-align: left;
            border-bottom: 1px solid #ddd;
        }
        th {
            background-color: #3498db;
            color: white;
            font-weight: 600;
        }
        tr:hover {
            background-color: #f5f5f5;
        }
        .positive { color: #27ae60; }
        .negative { color: #e74c3c; }
        .chart {
            background-color: #f8f9fa;
            padding: 15px;
            border-radius: 4px;
            overflow-x: auto;
            font-family: "Consolas", "Monaco", monospace;
            font-size: 12px;
            line-height: 1.2;
        }
        .footer {
            margin-top: 40px;
            padding-top: 20px;
            border-top: 1px solid #ddd;
            text-align: center;
            color: #777;
        }
    )";
}

std::string HtmlFormatter::format_performance_html(const BacktestResult& result) const {
    std::ostringstream oss;
    
    auto format_value = [](double value, const std::string& suffix = "") -> std::string {
        std::ostringstream o;
        o << std::fixed << std::setprecision(2) << value << suffix;
        return o.str();
    };
    
    auto format_value3 = [](double value, const std::string& suffix = "") -> std::string {
        std::ostringstream o;
        o << std::fixed << std::setprecision(3) << value << suffix;
        return o.str();
    };
    
    auto color_class = [](double value) -> std::string {
        return value >= 0 ? "positive" : "negative";
    };
    
    oss << "<table>" << std::endl;
    oss << "<tr><th>指标</th><th>数值</th></tr>" << std::endl;
    oss << "<tr><td>总收益率</td><td class=\"" << color_class(result.total_return) << "\">" 
        << format_value(result.total_return * 100, "%") << "</td></tr>" << std::endl;
    oss << "<tr><td>年化收益率</td><td class=\"" << color_class(result.annualized_return) << "\">" 
        << format_value(result.annualized_return * 100, "%") << "</td></tr>" << std::endl;
    oss << "<tr><td>最大回撤</td><td class=\"negative\">" 
        << format_value(result.max_drawdown * 100, "%") << "</td></tr>" << std::endl;
    oss << "<tr><td>夏普比率</td><td>" << format_value3(result.sharpe_ratio) << "</td></tr>" << std::endl;
    oss << "<tr><td>胜率</td><td>" << format_value(result.win_rate * 100, "%") << "</td></tr>" << std::endl;
    oss << "<tr><td>盈亏比</td><td>" << format_value3(result.profit_factor) << "</td></tr>" << std::endl;
    oss << "<tr><td>总交易次数</td><td>" << result.total_trades << "</td></tr>" << std::endl;
    oss << "<tr><td>盈利次数</td><td>" << result.winning_trades << "</td></tr>" << std::endl;
    oss << "<tr><td>最终权益</td><td>" << format_value(result.equity_curve.empty() ? 0.0 : result.equity_curve.back()) 
        << "</td></tr>" << std::endl;
    oss << "</table>" << std::endl;
    
    return oss.str();
}

std::string HtmlFormatter::format_trades_html(const BacktestResult& result) const {
    std::ostringstream oss;
    
    if (result.trades.empty()) {
        return "<p><em>无交易记录</em></p>";
    }
    
    oss << "<table>" << std::endl;
    oss << "<tr><th>方向</th><th>日期</th><th>价格</th><th>股数</th><th>盈亏</th></tr>" << std::endl;
    
    for (const auto& trade : result.trades) {
        std::string dir_str = (trade.direction == Direction::BUY) ? "买入" : 
                              (trade.direction == Direction::SELL) ? "卖出" : "持有";
        
        oss << "<tr>" << std::endl;
        oss << "<td>" << dir_str << "</td>" << std::endl;
        oss << "<td>" << trade.date << "</td>" << std::endl;
        oss << "<td>" << std::fixed << std::setprecision(2) << trade.price << "</td>" << std::endl;
        oss << "<td>" << trade.shares << "</td>" << std::endl;
        
        if (trade.direction == Direction::SELL) {
            std::string color = trade.pnl >= 0 ? "positive" : "negative";
            oss << "<td class=\"" << color << "\">" << std::setprecision(2) << trade.pnl << "</td>" << std::endl;
        } else {
            oss << "<td>-</td>" << std::endl;
        }
        
        oss << "</tr>" << std::endl;
    }
    
    oss << "</table>" << std::endl;
    
    return oss.str();
}

std::string HtmlFormatter::format_ascii_chart_html(const std::string& ascii_chart) const {
    std::ostringstream oss;
    oss << "<pre class=\"chart\">" << ascii_chart << "</pre>";
    return oss.str();
}

std::string HtmlFormatter::format_summary_html(const PortfolioResult& portfolio) const {
    std::ostringstream oss;
    
    oss << "<table>" << std::endl;
    oss << "<tr><th>指标</th><th>数值</th></tr>" << std::endl;
    oss << "<tr><td>股票数量</td><td>" << portfolio.results.size() << "</td></tr>" << std::endl;
    oss << "<tr><td>平均收益率</td><td class=\"" 
        << (portfolio.portfolio_total_return >= 0 ? "positive" : "negative") << "\">" 
        << std::fixed << std::setprecision(2) << (portfolio.portfolio_total_return * 100) << "%</td></tr>" << std::endl;
    oss << "<tr><td>平均夏普比率</td><td>" << std::setprecision(3) << portfolio.portfolio_sharpe << "</td></tr>" << std::endl;
    oss << "<tr><td>总交易次数</td><td>" << portfolio.total_trades_all << "</td></tr>" << std::endl;
    oss << "</table>" << std::endl;
    
    return oss.str();
}

// ==================== ReportGenerator 实现 ====================

ReportGenerator::ReportGenerator(ReportFormat format) : current_format_(format) {
    if (format == ReportFormat::HTML) {
        formatter_ = std::make_unique<HtmlFormatter>();
    } else {
        formatter_ = std::make_unique<MarkdownFormatter>();
    }
}

bool ReportGenerator::generate(const BacktestResult& result,
                                const std::string& ascii_chart,
                                const std::string& output_path,
                                const std::string& title) {
    try {
        // 生成报告内容
        std::string content = formatter_->format_report(result, ascii_chart, title);
        
        // 写入文件
        std::ofstream file(output_path, std::ios::out | std::ios::trunc);
        if (!file.is_open()) {
            std::cerr << "错误：无法打开文件进行写入: " << output_path << std::endl;
            return false;
        }
        
        file << content;
        file.close();
        
        std::cout << "报告已生成: " << output_path << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "生成报告时出错: " << e.what() << std::endl;
        return false;
    }
}

bool ReportGenerator::generate_portfolio(const PortfolioResult& portfolio,
                                         const std::vector<std::string>& individual_charts,
                                         const std::string& output_path,
                                         const std::string& title) {
    try {
        std::string content = formatter_->format_portfolio(portfolio, individual_charts);
        
        std::ofstream file(output_path, std::ios::out | std::ios::trunc);
        if (!file.is_open()) {
            std::cerr << "错误：无法打开文件进行写入: " << output_path << std::endl;
            return false;
        }
        
        file << content;
        file.close();
        
        std::cout << "组合报告已生成: " << output_path << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "生成组合报告时出错: " << e.what() << std::endl;
        return false;
    }
}

void ReportGenerator::set_format(ReportFormat format) {
    if (format == current_format_) return;
    
    current_format_ = format;
    if (format == ReportFormat::HTML) {
        formatter_ = std::make_unique<HtmlFormatter>();
    } else {
        formatter_ = std::make_unique<MarkdownFormatter>();
    }
}

ReportFormat ReportGenerator::get_format() const {
    return current_format_;
}

std::string ReportGenerator::get_extension() const {
    return formatter_->get_extension();
}

} // namespace backtester
