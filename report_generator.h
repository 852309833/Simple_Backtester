#ifndef REPORT_GENERATOR_H
#define REPORT_GENERATOR_H

#include "data_types.h"
#include <string>
#include <vector>
#include <memory>

namespace backtester {

// 报告格式枚举
enum class ReportFormat {
    MARKDOWN,
    HTML
};

// 报告格式化器接口（策略模式）
class ReportFormatter {
public:
    virtual ~ReportFormatter() = default;
    
    // 格式化完整报告
    virtual std::string format_report(const BacktestResult& result,
                                       const std::string& ascii_chart,
                                       const std::string& title) const = 0;
    
    // 格式化组合报告
    virtual std::string format_portfolio(const PortfolioResult& portfolio,
                                          const std::vector<std::string>& individual_charts) const = 0;
    
    // 获取文件扩展名
    virtual std::string get_extension() const = 0;
};

// Markdown格式器
class MarkdownFormatter : public ReportFormatter {
public:
    std::string format_report(const BacktestResult& result,
                               const std::string& ascii_chart,
                               const std::string& title) const override;
    
    std::string format_portfolio(const PortfolioResult& portfolio,
                                  const std::vector<std::string>& individual_charts) const override;
    
    std::string get_extension() const override { return ".md"; }

private:
    std::string format_performance_table(const BacktestResult& result) const;
    std::string format_trades_table(const BacktestResult& result) const;
    std::string format_summary_table(const PortfolioResult& portfolio) const;
};

// HTML格式器
class HtmlFormatter : public ReportFormatter {
public:
    std::string format_report(const BacktestResult& result,
                               const std::string& ascii_chart,
                               const std::string& title) const override;
    
    std::string format_portfolio(const PortfolioResult& portfolio,
                                  const std::vector<std::string>& individual_charts) const override;
    
    std::string get_extension() const override { return ".html"; }

private:
    std::string generate_css() const;
    std::string format_performance_html(const BacktestResult& result) const;
    std::string format_trades_html(const BacktestResult& result) const;
    std::string format_ascii_chart_html(const std::string& ascii_chart) const;
    std::string format_summary_html(const PortfolioResult& portfolio) const;
};

// 报告生成器
class ReportGenerator {
public:
    // 构造函数
    explicit ReportGenerator(ReportFormat format = ReportFormat::MARKDOWN);
    
    // 生成单只股票报告
    bool generate(const BacktestResult& result,
                  const std::string& ascii_chart,
                  const std::string& output_path,
                  const std::string& title = "回测报告");
    
    // 生成组合报告
    bool generate_portfolio(const PortfolioResult& portfolio,
                           const std::vector<std::string>& individual_charts,
                           const std::string& output_path,
                           const std::string& title = "组合回测报告");
    
    // 切换格式
    void set_format(ReportFormat format);
    
    // 获取当前格式
    ReportFormat get_format() const;
    
    // 获取文件扩展名
    std::string get_extension() const;

private:
    std::unique_ptr<ReportFormatter> formatter_;
    ReportFormat current_format_;
};

} // namespace backtester

#endif // REPORT_GENERATOR_H
