#include "data_types.h"
#include "csv_reader.h"
#include "strategy.h"
#include "backtester.h"
#include "statistics.h"
#include "ascii_chart.h"
#include "report_generator.h"

#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <filesystem>
#include <iomanip>

using namespace backtester;

// 打印帮助信息
void print_help(const std::string& program_name) {
    std::cout << "SimpleBacktester - 双均线交叉策略回测器" << std::endl;
    std::cout << "用法: " << program_name << " <数据目录> <快线周期> <慢线周期> <初始资金> [选项]" << std::endl;
    std::cout << std::endl;
    std::cout << "参数:" << std::endl;
    std::cout << "  <数据目录>    CSV数据文件所在目录" << std::endl;
    std::cout << "  <快线周期>    快速移动平均线周期 (如: 5)" << std::endl;
    std::cout << "  <慢线周期>    慢速移动平均线周期 (如: 20)" << std::endl;
    std::cout << "  <初始资金>    每只股票的初始资金 (如: 100000)" << std::endl;
    std::cout << std::endl;
    std::cout << "选项:" << std::endl;
    std::cout << "  --format <格式>  报告格式: markdown 或 html (默认: markdown)" << std::endl;
    std::cout << "  --output <路径>  输出文件路径 (默认: report.md)" << std::endl;
    std::cout << "  --help           显示此帮助信息" << std::endl;
    std::cout << std::endl;
    std::cout << "示例:" << std::endl;
    std::cout << "  " << program_name << " E:\\data 5 20 100000" << std::endl;
    std::cout << "  " << program_name << " E:\\data 10 30 50000 --format html --output result.html" << std::endl;
}

// 命令行参数结构体
struct CommandLineArgs {
    std::string data_directory;
    int fast_period = 0;
    int slow_period = 0;
    double initial_capital = 0.0;
    ReportFormat format = ReportFormat::MARKDOWN;
    std::string output_path = "report.md";
    bool help = false;
    bool valid = false;
};

// 解析命令行参数
CommandLineArgs parse_args(int argc, char* argv[]) {
    CommandLineArgs args;
    
    if (argc < 2) {
        return args;  // 无效
    }
    
    if (std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h") {
        args.help = true;
        args.valid = true;
        return args;
    }
    
    if (argc < 5) {
        std::cerr << "错误：参数不足" << std::endl;
        return args;
    }
    
    args.data_directory = argv[1];
    
    try {
        args.fast_period = std::stoi(argv[2]);
        args.slow_period = std::stoi(argv[3]);
        args.initial_capital = std::stod(argv[4]);
    } catch (const std::exception& e) {
        std::cerr << "错误：参数格式无效 - " << e.what() << std::endl;
        return args;
    }
    
    // 解析可选参数
    for (int i = 5; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "--format" && i + 1 < argc) {
            std::string format = argv[++i];
            if (format == "html" || format == "HTML") {
                args.format = ReportFormat::HTML;
                if (args.output_path == "report.md") {
                    args.output_path = "report.html";
                }
            }
        }
        else if (arg == "--output" && i + 1 < argc) {
            args.output_path = argv[++i];
        }
        else if (arg == "--help" || arg == "-h") {
            args.help = true;
            return args;
        }
    }
    
    // 验证参数
    if (args.fast_period <= 0 || args.slow_period <= 0) {
        std::cerr << "错误：均线周期必须为正数" << std::endl;
        return args;
    }
    
    if (args.fast_period >= args.slow_period) {
        std::cerr << "错误：快线周期必须小于慢线周期" << std::endl;
        return args;
    }
    
    if (args.initial_capital <= 0) {
        std::cerr << "错误：初始资金必须大于0" << std::endl;
        return args;
    }
    
    if (!std::filesystem::exists(args.data_directory)) {
        std::cerr << "错误：数据目录不存在: " << args.data_directory << std::endl;
        return args;
    }
    
    args.valid = true;
    return args;
}

// 主函数
int main(int argc, char* argv[]) {
    // 解析参数
    CommandLineArgs args = parse_args(argc, argv);
    
    if (!args.valid) {
        print_help(argv[0]);
        return 1;
    }
    
    if (args.help) {
        print_help(argv[0]);
        return 0;
    }
    
    // 显示参数信息
    std::cout << "========================================" << std::endl;
    std::cout << "SimpleBacktester - 双均线交叉策略回测器" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "数据目录: " << args.data_directory << std::endl;
    std::cout << "快线周期: " << args.fast_period << std::endl;
    std::cout << "慢线周期: " << args.slow_period << std::endl;
    std::cout << "初始资金: " << std::fixed << std::setprecision(2) << args.initial_capital << std::endl;
    std::cout << "报告格式: " << (args.format == ReportFormat::HTML ? "HTML" : "Markdown") << std::endl;
    std::cout << "输出文件: " << args.output_path << std::endl;
    std::cout << "========================================" << std::endl << std::endl;
    
    try {
        // 执行批量回测
        PortfolioResult portfolio = PortfolioBacktester::run_directory(
            args.data_directory,
            args.fast_period,
            args.slow_period,
            args.initial_capital
        );
        
        if (portfolio.results.empty()) {
            std::cerr << "没有成功完成任何回测，程序退出" << std::endl;
            return 1;
        }
        
        // 计算所有结果的统计指标
        for (auto& result : portfolio.results) {
            int trading_days = static_cast<int>(result.bars.size());
            Statistics::calculate_all(result, trading_days);
        }
        
        // 计算组合统计
        Statistics::calculate_portfolio_stats(portfolio);
        
        // 生成ASCII图表
        std::vector<std::string> charts;
        for (const auto& result : portfolio.results) {
            if (!result.equity_curve.empty()) {
                std::string chart = AsciiChart::render(result.equity_curve, 15, 60);
                charts.push_back(chart);
            }
        }
        
        // 生成报告
        ReportGenerator generator(args.format);
        bool success = generator.generate_portfolio(portfolio, charts, args.output_path);
        
        if (!success) {
            std::cerr << "生成报告失败" << std::endl;
            return 1;
        }
        
        // 打印摘要
        std::cout << std::endl << "========================================" << std::endl;
        std::cout << "回测完成！" << std::endl;
        std::cout << "========================================" << std::endl;
        std::cout << "成功回测股票数: " << portfolio.results.size() << std::endl;
        std::cout << "总交易次数: " << portfolio.total_trades_all << std::endl;
        std::cout << "组合平均收益率: " << std::fixed << std::setprecision(2) 
                  << (portfolio.portfolio_total_return * 100) << "%" << std::endl;
        std::cout << "组合平均夏普比率: " << std::setprecision(3) 
                  << portfolio.portfolio_sharpe << std::endl;
        std::cout << "报告已保存至: " << args.output_path << std::endl;
        std::cout << "========================================" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "程序执行出错: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
