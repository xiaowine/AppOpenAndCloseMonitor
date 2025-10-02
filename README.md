# WindowMonitorTool 使用说明

## 概述

WindowMonitorTool 是一个 C++ 窗口监控工具类，可以监控 Windows 系统中应用程序窗口的打开和关闭事件。该工具类采用模块化设计，将核心监控逻辑与窗口工具函数分离，提供了简洁的回调接口，便于集成到其他项目中。

## 架构设计

### 核心组件

1. **WindowMonitorTool** - 核心监控类
   - 专注于窗口事件的监控和管理
   - 使用 Windows 事件钩子检测窗口事件
   - 提供回调接口处理事件

2. **WindowUtils** - 窗口工具类
   - 纯静态工具类，提供窗口相关的实用函数
   - 负责窗口信息获取和窗口类型判断
   - 可独立使用，便于代码复用

3. **WindowInfo** - 窗口信息结构体
   - 封装窗口的基本信息
   - 使用 explicit 构造函数防止隐式转换

## 特性

- 监控应用程序窗口的打开事件
- 监控应用程序窗口的关闭事件（支持两种关闭方式：DESTROY 和 HIDE）
- 智能过滤系统窗口，只监控用户可交互的应用程序窗口
- 支持自定义回调函数处理事件
- 线程安全的事件处理
- 模块化设计，职责分离
- 简洁易用的 API
- 完整的代码文档和注释

## 基本用法

### 1. 包含头文件

```cpp
#include "WindowMonitorTool.h"
// 如果需要直接使用窗口工具函数，也可以包含：
// #include "WindowUtils.h"
```

### 2. 定义回调函数

```cpp
void OnWindowEvent(WindowEventType eventType, const WindowInfo& windowInfo) {
    switch (eventType) {
    case WindowEventType::OPENED:
        std::cout << "窗口打开: " << windowInfo.title << std::endl;
        std::cout << "  类名: " << windowInfo.className << std::endl;
        std::cout << "  句柄: 0x" << std::hex << reinterpret_cast<uintptr_t>(windowInfo.hwnd) << std::dec << std::endl;
        break;
        
    case WindowEventType::CLOSED_DESTROY:
        std::cout << "窗口关闭(销毁): " << windowInfo.title << std::endl;
        break;
        
    case WindowEventType::CLOSED_HIDE:
        std::cout << "窗口关闭(隐藏): " << windowInfo.title << std::endl;
        break;
    }
}
```

### 3. 创建和使用监控器

```cpp
// 创建监控器实例
auto monitor = std::make_unique<WindowMonitorTool>();

// 设置事件回调
monitor->SetEventCallback(OnWindowEvent);

// 启动监控
if (!monitor->Start()) {
    std::cerr << "启动监控失败" << std::endl;
    return 1;
}

// 消息循环（必需，用于接收 Windows 事件）
MSG msg;
while (GetMessage(&msg, nullptr, 0, 0)) {
    TranslateMessage(&msg);
    DispatchMessage(&msg);
}

// 停止监控（析构函数会自动调用）
monitor->Stop();
```

## API 参考

### WindowMonitorTool 类

#### 构造函数和析构函数
- `WindowMonitorTool()` - 构造函数
- `~WindowMonitorTool()` - 析构函数，自动停止监控

#### 主要方法
- `void SetEventCallback(const WindowEventCallback& callback)` - 设置事件回调函数
- `bool Start(bool enumerateExistingWindows = false)` - 启动监控
  - `enumerateExistingWindows`: 是否枚举当前已存在的窗口
- `void Stop()` - 停止监控
- `bool IsRunning() const` - 检查是否正在运行
- `size_t GetTrackedWindowCount() const` - 获取当前跟踪的窗口数量

### WindowUtils 工具类（新增）

WindowUtils 是一个纯静态工具类，提供所有窗口相关的实用函数：

#### 窗口信息获取
- `static std::string GetWindowTitle(HWND hwnd)` - 获取窗口标题（UTF-8编码）
- `static std::string GetWindowClassName(HWND hwnd)` - 获取窗口类名

#### 窗口状态检查
- `static bool IsValidWindow(HWND hwnd)` - 检查窗口句柄是否有效
- `static bool IsWindowVisibleAndValid(HWND hwnd)` - 检查窗口是否可见且有效
- `static bool IsTopLevelWindow(HWND hwnd)` - 检查是否为顶级窗口
- `static bool IsToolWindow(HWND hwnd)` - 检查是否为工具窗口
- `static bool HasCaptionOrAppWindow(HWND hwnd)` - 检查窗口是否有标题栏或为应用程序窗口

#### 核心过滤函数
- `static bool IsInteractableWindow(HWND hwnd)` - 检查窗口是否为用户可交互的应用程序窗口

### WindowInfo 结构体

包含窗口的基本信息：
- `HWND hwnd` - 窗口句柄
- `std::string title` - 窗口标题（UTF-8编码）
- `std::string className` - 窗口类名
- `explicit WindowInfo(HWND h)` - 构造函数（防止隐式转换）

### WindowEventType 枚举

- `OPENED` - 窗口打开事件
- `CLOSED_DESTROY` - 窗口通过销毁方式关闭
- `CLOSED_HIDE` - 窗口通过隐藏方式关闭

### WindowEventCallback 类型

```cpp
using WindowEventCallback = std::function<void(WindowEventType eventType, const WindowInfo& windowInfo)>;
```

## 高级用法

### 使用 Lambda 表达式作为回调

```cpp
monitor->SetEventCallback([](WindowEventType eventType, const WindowInfo& windowInfo) {
    if (eventType == WindowEventType::OPENED) {
        // 只处理窗口打开事件
        std::cout << "新窗口: " << windowInfo.title << std::endl;
    }
});
```

### 集成到类中

```cpp
class MyApplication {
private:
    std::unique_ptr<WindowMonitorTool> monitor;
    
public:
    void StartMonitoring() {
        monitor = std::make_unique<WindowMonitorTool>();
        
        // 使用成员函数作为回调
        monitor->SetEventCallback([this](WindowEventType eventType, const WindowInfo& windowInfo) {
            this->HandleWindowEvent(eventType, windowInfo);
        });
        
        monitor->Start();
    }
    
private:
    void HandleWindowEvent(WindowEventType eventType, const WindowInfo& windowInfo) {
        // 处理窗口事件
    }
};
```

### 直接使用 WindowUtils 工具类

```cpp
// 单独使用窗口工具函数
HWND hwnd = GetForegroundWindow();

if (WindowUtils::IsInteractableWindow(hwnd)) {
    std::string title = WindowUtils::GetWindowTitle(hwnd);
    std::string className = WindowUtils::GetWindowClassName(hwnd);
    
    std::cout << "当前活动窗口: " << title << " (" << className << ")" << std::endl;
}
```

## 窗口过滤逻辑

WindowUtils::IsInteractableWindow() 使用以下四步过滤逻辑：

1. **基本有效性检查** - 窗口必须有效且可见
2. **工具窗口过滤** - 排除具有 WS_EX_TOOLWINDOW 样式的窗口
3. **顶级窗口检查** - 必须是顶级窗口（非子窗口）
4. **应用程序窗口验证** - 必须有标题栏或被标记为应用程序窗口

这样可以有效过滤掉系统窗口、控件、工具栏等，只保留真正的用户应用程序窗口。

## 编译说明

### 项目文件结构
```
WindowMonitorTool.h/.cpp    - 核心监控类
WindowUtils.h/.cpp          - 窗口工具类
example_usage.cpp           - 使用示例
CMakeLists.txt             - 构建配置
```

这将生成：
- `WindowMonitorTool` - 静态库（包含核心监控类和工具类）
- `WindowMonitorExample` - 使用工具类的示例程序
- `AppCloseMonitor` - 原始示例程序

## 注意事项

### 使用限制
1. **主线程要求** - 必须在主线程中运行消息循环，以接收 Windows 事件
2. **单例限制** - 该工具类使用单例模式，同时只能有一个实例运行
3. **线程安全** - 回调函数会在 Windows 事件线程中调用，注意线程安全
4. **消息循环** - 必须有活跃的消息循环才能接收到窗口事件

### 设计考虑
1. **职责分离** - WindowMonitorTool 专注监控，WindowUtils 专注工具函数
2. **代码复用** - WindowUtils 可独立使用，便于在其他项目中复用
3. **类型安全** - 使用 explicit 构造函数防止意外的隐式转换
4. **资源管理** - 析构函数自动清理资源，无需手动管理

### 性能考虑
1. **事件过滤** - 在底层就过滤掉不相关的事件，减少回调调用
2. **UTF-8 转换** - 窗口标题自动转换为 UTF-8，支持国际化
3. **内存管理** - 使用 RAII 和智能指针管理资源
