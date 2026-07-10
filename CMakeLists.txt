cmake_minimum_required(VERSION 3.14)
project(SimpleBacktester VERSION 1.0.0 LANGUAGES CXX)

# C++17 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 编译选项
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -O2)
elseif(MSVC)
    add_compile_options(/W4 /O2)
endif()

# 源文件列表
set(SOURCES
    main.cpp
    csv_reader.cpp
    strategy.cpp
    backtester.cpp
    statistics.cpp
    ascii_chart.cpp
    report_generator.cpp
)

# 头文件列表
set(HEADERS
    data_types.h
    csv_reader.h
    strategy.h
    backtester.h
    statistics.h
    ascii_chart.h
    report_generator.h
)

# 创建可执行文件
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# 链接文件系统库（C++17的std::filesystem在某些编译器上需要显式链接）
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
    if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS "9.0")
        target_link_libraries(${PROJECT_NAME} stdc++fs)
    endif()
endif()

# 安装目标
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
)

# 打印配置信息
message(STATUS "")
message(STATUS "SimpleBacktester 配置信息:")
message(STATUS "  版本: ${PROJECT_VERSION}")
message(STATUS "  C++标准: C++${CMAKE_CXX_STANDARD}")
message(STATUS "  编译器: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "  源文件: ${SOURCES}")
message(STATUS "")
