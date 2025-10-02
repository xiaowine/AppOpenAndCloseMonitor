#include "WindowMonitorTool.h"
#include <iostream>

// 静态成员初始化
WindowMonitorTool* WindowMonitorTool::instance = nullptr;

/**
 * @brief 构造函数 - 初始化窗口监控工具
 *
 * 设置初始状态并注册当前实例为全局单例
 */
WindowMonitorTool::WindowMonitorTool() : hWinEventHook(nullptr)
{
    instance = this;
}

/**
 * @brief 析构函数 - 清理资源
 *
 * 确保在对象销毁时停止监控并重置单例指针
 */
WindowMonitorTool::~WindowMonitorTool()
{
    Stop();
    instance = nullptr;
}

/**
 * @brief 设置窗口事件回调函数
 *
 * 允许用户自定义处理窗口事件的回调函数
 *
 * @param callback 事件回调函数，当检测到窗口事件时会被调用
 */
void WindowMonitorTool::SetEventCallback(const WindowEventCallback& callback)
{
    eventCallback = callback;
}

/**
 * @brief 启动窗口监控系统
 *
 * 设置 Windows 事件钩子开始监控窗口事件，并可选择性地枚举当前已存在的窗口
 *
 * @param enumerateExistingWindows 如果为 true，会枚举当前已存在的窗口并触发 OPENED 事件
 * @return bool 成功启动返回 true，失败（如已经在运行或钩子设置失败）返回 false
 */
bool WindowMonitorTool::Start(bool enumerateExistingWindows)
{
    if (hWinEventHook)
    {
        return false; // 已经在运行，避免重复启动
    }

    // 设置 Windows 事件钩子，监控所有进程的窗口事件
    hWinEventHook = SetWinEventHook(
        EVENT_MIN, // 监控最小事件范围
        EVENT_MAX, // 监控最大事件范围
        nullptr, // 模块句柄（nullptr = 当前进程）
        WinEventProc, // 事件处理回调函数
        0, // 进程 ID（0 = 所有进程）
        0, // 线程 ID（0 = 所有线程）
        WINEVENT_OUTOFCONTEXT // 异步调用标志
    );

    if (!hWinEventHook)
    {
        return false; // 钩子设置失败
    }

    // 如果需要，枚举当前已存在的窗口
    // 这对于在启动时发现所有当前运行的应用程序很有用
    if (enumerateExistingWindows)
    {
        EnumWindows(EnumWindowsProc, reinterpret_cast<LPARAM>(this));
    }

    return true;
}

/**
 * @brief 停止窗口监控
 *
 * 移除事件钩子并清理所有跟踪的窗口数据
 */
void WindowMonitorTool::Stop()
{
    if (hWinEventHook)
    {
        UnhookWinEvent(hWinEventHook); // 移除事件钩子
        hWinEventHook = nullptr;
    }
    trackedWindows.clear(); // 清空跟踪的窗口列表
}

/**
 * @brief 检查监控系统是否正在运行
 *
 * @return bool 如果事件钩子已设置并正在运行返回 true，否则返回 false
 */
bool WindowMonitorTool::IsRunning() const
{
    return hWinEventHook != nullptr;
}

/**
 * @brief 获取当前跟踪的窗口数量
 *
 * @return size_t 当前被监控系统跟踪的窗口数量
 */
size_t WindowMonitorTool::GetTrackedWindowCount() const
{
    return trackedWindows.size();
}

/**
 * @brief 处理窗口事件的核心逻辑
 *
 * 根据不同的事件类型决定是添加窗口到跟踪列表还是从列表中移除
 *
 * @param event Windows 事件类型（如 EVENT_OBJECT_CREATE, EVENT_OBJECT_DESTROY 等）
 * @param hwnd 相关的窗口句柄
 */
void WindowMonitorTool::OnWindowEvent(DWORD event, HWND hwnd)
{
    if (!eventCallback)
    {
        return; // 没有设置回调函数，直接返回
    }

    switch (event)
    {
    case EVENT_OBJECT_CREATE: // 窗口创建事件
    case EVENT_OBJECT_SHOW: // 窗口显示事件
        {
            // 检查是否为可交互窗口且未被跟踪
            if (WindowUtils::IsInteractableWindow(hwnd) && trackedWindows.find(hwnd) == trackedWindows.end())
            {
                trackedWindows.insert(hwnd); // 添加到跟踪列表
                const WindowInfo windowInfo(hwnd); // 创建窗口信息对象
                eventCallback(WindowEventType::OPENED, windowInfo); // 触发回调
            }
            break;
        }

    case EVENT_OBJECT_DESTROY: // 窗口销毁事件
        {
            // 查找窗口是否在跟踪列表中
            if (const auto it = trackedWindows.find(hwnd); it != trackedWindows.end())
            {
                const WindowInfo windowInfo(hwnd); // 创建窗口信息对象
                trackedWindows.erase(it); // 从跟踪列表移除
                eventCallback(WindowEventType::CLOSED_DESTROY, windowInfo); // 触发回调
            }
            break;
        }

    case EVENT_OBJECT_HIDE: // 窗口隐藏事件
        {
            // 某些应用程序关闭时会隐藏窗口而不是销毁
            if (const auto it = trackedWindows.find(hwnd); it != trackedWindows.end())
            {
                const WindowInfo windowInfo(hwnd); // 创建窗口信息对象
                trackedWindows.erase(it); // 从跟踪列表移除
                eventCallback(WindowEventType::CLOSED_HIDE, windowInfo); // 触发回调
            }
            break;
        }
    default:
        ; // 忽略其他事件类型
    }
}

/**
 * @brief Windows 事件钩子的静态回调函数
 *
 * 这是由 Windows 系统调用的回调函数，用于通知窗口相关事件
 * 由于是静态函数，需要通过单例实例来访问对象方法
 *
 * @param hWinEventHook 事件钩子句柄（未使用）
 * @param event 事件类型
 * @param hwnd 相关窗口句柄
 * @param idObject 对象标识符，只处理窗口对象事件
 * @param idChild 子对象标识符（未使用）
 * @param dwEventThread 事件发生的线程ID（未使用）
 * @param dwmsEventTime 事件发生的时间戳（未使用）
 */
VOID CALLBACK WindowMonitorTool::WinEventProc(
    HWINEVENTHOOK /*hWinEventHook*/,
    DWORD event,
    HWND hwnd,
    LONG idObject,
    LONG /*idChild*/,
    DWORD /*dwEventThread*/,
    DWORD /*dwmsEventTime*/
)
{
    // 只处理窗口对象事件，确保实例存在
    if (idObject != OBJID_WINDOW || !instance)
    {
        return;
    }

    // 委托给实例方法处理具体事件
    instance->OnWindowEvent(event, hwnd);
}

/**
 * @brief 枚举现有窗口的回调函数
 *
 * 与 EnumWindows API 配合使用，用于在监控启动时发现所有当前存在的应用程序窗口
 *
 * @param hwnd 当前被枚举的窗口句柄
 * @param lParam 用户自定义参数，这里是 WindowMonitorTool 实例指针
 * @return BOOL 返回 TRUE 继续枚举下一个窗口，FALSE 停止枚举
 */
BOOL CALLBACK WindowMonitorTool::EnumWindowsProc(const HWND hwnd, LPARAM lParam)
{
    const auto monitor = reinterpret_cast<WindowMonitorTool*>(lParam);

    // 检查是否为可交互的应用程序窗口
    if (WindowUtils::IsInteractableWindow(hwnd))
    {
        monitor->trackedWindows.insert(hwnd); // 添加到跟踪列表

        // 如果设置了回调函数，触发窗口打开事件
        if (monitor->eventCallback)
        {
            const WindowInfo windowInfo(hwnd);
            monitor->eventCallback(WindowEventType::OPENED, windowInfo);
        }
    }

    return TRUE; // 继续枚举下一个窗口
}
