#ifndef ASCII_CHART_H
#define ASCII_CHART_H

#include <vector>
#include <string>

namespace backtester {

// ASCII曲线渲染器
class AsciiChart {
public:
    // 渲染单条曲线
    // 参数：
    //   data - 数值序列
    //   height - 图表高度（行数）
    //   width - 图表宽度（字符列数）
    //   curve_char - 曲线字符（默认 '*'）
    // 返回：格式化后的ASCII图表字符串
    static std::string render(const std::vector<double>& data,
                               int height = 20,
                               int width = 80,
                               char curve_char = '*');
    
    // 渲染双曲线对比（如策略权益 vs 买入持有）
    static std::string render_comparison(const std::vector<double>& data1,
                                          const std::vector<double>& data2,
                                          int height = 20,
                                          int width = 80,
                                          char char1 = '*',
                                          char char2 = '#');
    
    // 渲染带标题的完整图表
    static std::string render_with_title(const std::vector<double>& data,
                                          const std::string& title,
                                          int height = 20,
                                          int width = 80);

private:
    // 将数据点映射到行索引
    static int map_to_row(double value, double min_val, double max_val, int height);
    
    // 将索引映射到列
    static int map_to_column(size_t index, size_t data_size, int width);
    
    // 创建画布
    static std::vector<std::string> create_canvas(int height, int width);
    
    // 绘制坐标轴
    static void draw_axes(std::vector<std::string>& canvas, 
                         int y_axis_col,
                         int x_axis_row);
    
    // 绘制曲线
    static void draw_curve(std::vector<std::string>& canvas,
                           const std::vector<double>& data,
                           double min_val,
                           double max_val,
                           char curve_char);
    
    // 将画布转换为字符串
    static std::string canvas_to_string(const std::vector<std::string>& canvas);
    
    // 格式化数值标签
    static std::string format_label(double value, int width);
};

} // namespace backtester

#endif // ASCII_CHART_H
