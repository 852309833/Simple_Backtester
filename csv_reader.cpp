#include "csv_reader.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <sstream>
#include <stdexcept>

namespace {

std::string to_lower_copy(const std::string& str) {
    std::string out = str;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return out;
}

} // namespace

namespace backtester {

CsvReader::CsvReader(const std::string& filename)
    : filename_(filename), file_(filename) {
    if (!file_.is_open()) {
        throw std::runtime_error("无法打开CSV文件: " + filename);
    }
}

CsvReader::~CsvReader() = default;

void CsvReader::set_column_mapping(const std::unordered_map<std::string, std::string>& mapping) {
    column_mapping_ = mapping;
}

std::vector<Bar> CsvReader::read_all() {
    std::string header_line;
    if (!std::getline(file_, header_line)) {
        return {};
    }

    const auto headers = split_line(header_line);
    const ColumnIndices indices = parse_header(headers);

    if (indices.date_idx < 0 || indices.close_idx < 0) {
        throw std::runtime_error("CSV缺少必要列（日期/收盘价）: " + filename_);
    }

    std::vector<Bar> bars;
    std::string line;
    while (std::getline(file_, line)) {
        if (trim(line).empty()) {
            continue;
        }

        const auto fields = split_line(line);
        const auto get_field = [&fields, this](int idx) -> std::string {
            if (idx < 0 || idx >= static_cast<int>(fields.size())) {
                return "";
            }
            return trim(fields[static_cast<size_t>(idx)]);
        };

        Bar bar;
        bar.date = get_field(indices.date_idx);
        bar.open = indices.open_idx >= 0 ? parse_double(get_field(indices.open_idx)) : 0.0;
        bar.high = indices.high_idx >= 0 ? parse_double(get_field(indices.high_idx)) : 0.0;
        bar.low = indices.low_idx >= 0 ? parse_double(get_field(indices.low_idx)) : 0.0;
        bar.close = parse_double(get_field(indices.close_idx));
        bar.volume = indices.volume_idx >= 0 ? parse_double(get_field(indices.volume_idx)) : 0.0;

        if (bar.date.empty() || bar.close <= 0.0) {
            continue;
        }

        if (bar.open <= 0.0) {
            bar.open = bar.close;
        }
        if (bar.high <= 0.0) {
            bar.high = bar.close;
        }
        if (bar.low <= 0.0) {
            bar.low = bar.close;
        }

        bars.push_back(std::move(bar));
    }

    return bars;
}

CsvReader::ColumnIndices CsvReader::parse_header(const std::vector<std::string>& headers) {
    ColumnIndices indices;
    indices.date_idx = find_column_index(headers, {"date", "datetime", "trade_date", "时间", "日期"});
    indices.open_idx = find_column_index(headers, {"open", "开盘价", "开盘"});
    indices.high_idx = find_column_index(headers, {"high", "最高价", "最高"});
    indices.low_idx = find_column_index(headers, {"low", "最低价", "最低"});
    indices.close_idx = find_column_index(headers, {"close", "adj close", "收盘价", "收盘"});
    indices.volume_idx = find_column_index(headers, {"volume", "成交量", "成交"});
    return indices;
}

int CsvReader::find_column_index(const std::vector<std::string>& headers,
                                 const std::vector<std::string>& possible_names) {
    for (size_t i = 0; i < headers.size(); ++i) {
        const std::string header = to_lower(trim(headers[i]));
        for (const auto& name : possible_names) {
            if (header == to_lower(name)) {
                return static_cast<int>(i);
            }
        }
    }

    for (const auto& entry : column_mapping_) {
        for (size_t i = 0; i < headers.size(); ++i) {
            if (to_lower(trim(headers[i])) == to_lower(entry.first)) {
                for (size_t j = 0; j < headers.size(); ++j) {
                    if (to_lower(trim(headers[j])) == to_lower(entry.second)) {
                        return static_cast<int>(j);
                    }
                }
            }
        }
    }

    return -1;
}

std::vector<std::string> CsvReader::split_line(const std::string& line, char delimiter) {
    std::vector<std::string> fields;
    std::string current;
    bool in_quotes = false;

    for (char ch : line) {
        if (ch == '"') {
            in_quotes = !in_quotes;
            continue;
        }
        if (ch == delimiter && !in_quotes) {
            fields.push_back(current);
            current.clear();
        } else {
            current.push_back(ch);
        }
    }

    fields.push_back(current);
    return fields;
}

std::string CsvReader::trim(const std::string& str) {
    const auto begin = std::find_if_not(str.begin(), str.end(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
    });
    const auto end = std::find_if_not(str.rbegin(), str.rend(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
    }).base();

    if (begin >= end) {
        return "";
    }
    return std::string(begin, end);
}

std::string CsvReader::to_lower(const std::string& str) {
    std::string out = str;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return out;
}

double CsvReader::parse_double(const std::string& str) {
    if (str.empty()) {
        return 0.0;
    }
    try {
        return std::stod(str);
    } catch (const std::exception&) {
        return 0.0;
    }
}

std::vector<std::string> CsvFileFinder::find_csv_files(const std::string& directory) {
    std::vector<std::string> files;
    namespace fs = std::filesystem;

    if (!fs::exists(directory) || !fs::is_directory(directory)) {
        return files;
    }

    for (const auto& entry : fs::directory_iterator(directory)) {
        if (!entry.is_regular_file()) {
            continue;
        }
        const std::string ext = to_lower_copy(entry.path().extension().string());
        if (ext == ".csv") {
            files.push_back(entry.path().string());
        }
    }

    std::sort(files.begin(), files.end());
    return files;
}

std::string CsvFileFinder::extract_symbol(const std::string& filepath) {
    namespace fs = std::filesystem;
    return fs::path(filepath).stem().string();
}

} // namespace backtester
