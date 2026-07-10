#include "ascii_chart.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace backtester {

std::string AsciiChart::render(const std::vector<double>& data,
                               int height,
                               int width,
                               char curve_char) {
    if (data.empty() || height <= 1 || width <= 1) {
        return "(no data)";
    }

    const auto [min_it, max_it] = std::minmax_element(data.begin(), data.end());
    const double min_val = *min_it;
    const double max_val = *max_it;

    auto canvas = create_canvas(height, width);
    draw_axes(canvas, 0, height - 1);
    draw_curve(canvas, data, min_val, max_val, curve_char);

    return canvas_to_string(canvas);
}

std::string AsciiChart::render_comparison(const std::vector<double>& data1,
                                          const std::vector<double>& data2,
                                          int height,
                                          int width,
                                          char char1,
                                          char char2) {
    if (data1.empty() || data2.empty()) {
        return "(no data)";
    }

    const double min_val = std::min(*std::min_element(data1.begin(), data1.end()),
                                    *std::min_element(data2.begin(), data2.end()));
    const double max_val = std::max(*std::max_element(data1.begin(), data1.end()),
                                    *std::max_element(data2.begin(), data2.end()));

    auto canvas = create_canvas(height, width);
    draw_axes(canvas, 0, height - 1);
    draw_curve(canvas, data1, min_val, max_val, char1);
    draw_curve(canvas, data2, min_val, max_val, char2);

    return canvas_to_string(canvas);
}

std::string AsciiChart::render_with_title(const std::vector<double>& data,
                                          const std::string& title,
                                          int height,
                                          int width) {
    std::ostringstream oss;
    oss << title << "\n" << render(data, height, width);
    return oss.str();
}

int AsciiChart::map_to_row(double value, double min_val, double max_val, int height) {
    if (height <= 1) {
        return 0;
    }
    if (max_val <= min_val) {
        return height / 2;
    }
    const double normalized = (value - min_val) / (max_val - min_val);
    return static_cast<int>((1.0 - normalized) * (height - 1) + 0.5);
}

int AsciiChart::map_to_column(size_t index, size_t data_size, int width) {
    if (width <= 1 || data_size <= 1) {
        return 0;
    }
    return static_cast<int>(static_cast<double>(index) * (width - 1) / (data_size - 1) + 0.5);
}

std::vector<std::string> AsciiChart::create_canvas(int height, int width) {
    return std::vector<std::string>(static_cast<size_t>(height), std::string(static_cast<size_t>(width), ' '));
}

void AsciiChart::draw_axes(std::vector<std::string>& canvas, int y_axis_col, int x_axis_row) {
    if (canvas.empty() || canvas[0].empty()) {
        return;
    }

    for (auto& row : canvas) {
        if (y_axis_col >= 0 && y_axis_col < static_cast<int>(row.size())) {
            row[static_cast<size_t>(y_axis_col)] = '|';
        }
    }

    if (x_axis_row >= 0 && x_axis_row < static_cast<int>(canvas.size())) {
        std::fill(canvas[static_cast<size_t>(x_axis_row)].begin(),
                  canvas[static_cast<size_t>(x_axis_row)].end(),
                  '-');
        if (y_axis_col >= 0 && y_axis_col < static_cast<int>(canvas[0].size())) {
            canvas[static_cast<size_t>(x_axis_row)][static_cast<size_t>(y_axis_col)] = '+';
        }
    }
}

void AsciiChart::draw_curve(std::vector<std::string>& canvas,
                            const std::vector<double>& data,
                            double min_val,
                            double max_val,
                            char curve_char) {
    if (canvas.empty() || data.empty()) {
        return;
    }

    const int height = static_cast<int>(canvas.size());
    const int width = static_cast<int>(canvas[0].size());

    for (size_t i = 0; i < data.size(); ++i) {
        const int col = map_to_column(i, data.size(), width);
        const int row = map_to_row(data[i], min_val, max_val, height);
        if (row >= 0 && row < height && col >= 0 && col < width) {
            canvas[static_cast<size_t>(row)][static_cast<size_t>(col)] = curve_char;
        }
    }
}

std::string AsciiChart::canvas_to_string(const std::vector<std::string>& canvas) {
    std::ostringstream oss;
    for (size_t i = 0; i < canvas.size(); ++i) {
        if (i > 0) {
            oss << '\n';
        }
        oss << canvas[i];
    }
    return oss.str();
}

std::string AsciiChart::format_label(double value, int width) {
    std::ostringstream oss;
    oss << std::setw(width) << std::fixed << std::setprecision(2) << value;
    return oss.str();
}

} // namespace backtester
