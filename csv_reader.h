#ifndef CSV_READER_H
#define CSV_READER_H

#include "data_types.h"
#include <fstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <functional>

namespace backtester {

// CSV读取器类 - RAII封装
class CsvReader {
public:
    // 构造函数：打开文件
    explicit CsvReader(const std::string& filename);
    
    // 析构函数：自动关闭文件（RAII）
    ~CsvReader();
    
    // 禁用拷贝（文件句柄所有权唯一）
    CsvReader(const CsvReader&) = delete;
    CsvReader& operator=(const CsvReader&) = delete;
    
    // 允许移动
    CsvReader(CsvReader&& other) noexcept = default;
    CsvReader& operator=(CsvReader&& other) noexcept = default;
    
    // 读取所有数据
    std::vector<Bar> read_all();
    
    // 设置列名映射（可选，用于自定义CSV格式）
    void set_column_mapping(const std::unordered_map<std::string, std::string>& mapping);
    
    // 检查文件是否成功打开
    bool is_open() const { return file_.is_open(); }
    
    // 获取文件名
    std::string get_filename() const { return filename_; }

private:
    std::string filename_;
    std::ifstream file_;
    std::unordered_map<std::string, std::string> column_mapping_;
    
    // 列索引映射
    struct ColumnIndices {
        int date_idx = -1;
        int open_idx = -1;
        int high_idx = -1;
        int low_idx = -1;
        int close_idx = -1;
        int volume_idx = -1;
    };
    
    // 解析表头，识别列名
    ColumnIndices parse_header(const std::vector<std::string>& headers);
    
    // 智能匹配列名
    int find_column_index(const std::vector<std::string>& headers, 
                          const std::vector<std::string>& possible_names);
    
    // 分割CSV行
    std::vector<std::string> split_line(const std::string& line, char delimiter = ',');
    
    // 去除字符串两端空白
    std::string trim(const std::string& str);
    
    // 转换字符串为小写（用于不区分大小写的匹配）
    std::string to_lower(const std::string& str);
    
    // 将字符串转换为double（处理空值）
    double parse_double(const std::string& str);
};

// CSV文件发现器：扫描目录找到所有CSV文件
class CsvFileFinder {
public:
    // 扫描指定目录，返回所有CSV文件路径
    static std::vector<std::string> find_csv_files(const std::string& directory);
    
    // 从文件名提取股票代码
    static std::string extract_symbol(const std::string& filepath);
};

} // namespace backtester

#endif // CSV_READER_H
