cmake_minimum_required(VERSION 3.16)
project(AppCloseMonitor)

# 设置 C++ 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置编译器标志
if(MINGW)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")
    set(CMAKE_CXX_FLAGS_RELEASE "-O2 -DNDEBUG")
    set(CMAKE_CXX_FLAGS_DEBUG "-g -DDEBUG")
endif()

# Windows 特定的定义
if(WIN32)
    add_definitions(-DWIN32_LEAN_AND_MEAN)
    add_definitions(-DNOMINMAX)
    add_definitions(-DUNICODE -D_UNICODE)
endif()

# 源文件
set(WINDOW_MONITOR_SOURCES
    WindowMonitorTool.cpp
    WindowMonitorTool.h
    WindowUtils.cpp
    WindowUtils.h
)

set(REFACTORED_SOURCES
        ${WINDOW_MONITOR_SOURCES}
)

# 创建工具类库
add_library(WindowMonitorTool STATIC ${WINDOW_MONITOR_SOURCES})

# 创建使用工具类的示例程序
add_executable(WindowMonitorExample example_usage.cpp)
target_link_libraries(WindowMonitorExample WindowMonitorTool)

# Windows 链接库
if(WIN32)
    target_link_libraries(WindowMonitorTool user32)
    target_link_libraries(WindowMonitorExample user32)
endif()
