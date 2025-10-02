#pragma once
#include <windows.h>
#include <string>
#include <functional>
#include <unordered_set>
#include "WindowUtils.h"

/**
 * @brief 窗口信息结构体
 *
 * 封装窗口的基本信息，包括句柄、标题和类名。
 * 使用 explicit 构造函数防止意外的隐式类型转换。
 */
struct WindowInfo {
    HWND hwnd;              ///< 窗口句柄
    std::string title;      ///< 窗口标题（UTF-8 编码）
    std::string className;  ///< 窗口类名

    /**
     * @brief 构造函数 - 从窗口句柄创建窗口信息
     *
     * @param h 窗口句柄
     * @note 使用 explicit 关键字防止隐式转换
     */
    explicit WindowInfo(HWND h) : hwnd(h) {
        title = WindowUtils::GetWindowTitle(h);
        className = WindowUtils::GetWindowClassName(h);
    }
};

/**
 * @brief 窗口事件类型枚举
 *
 * 定义了窗口监控系统可以检测到的不同类型的窗口事件
 */
enum class WindowEventType {
    OPENED,          ///< 窗口打开事件 (EVENT_OBJECT_CREATE/SHOW)
    CLOSED_DESTROY,  ///< 窗口通过销毁方式关闭 (EVENT_OBJECT_DESTROY)
    CLOSED_HIDE      ///< 窗口通过隐藏方式关闭 (EVENT_OBJECT_HIDE)
};

/**
 * @brief 窗口事件回调函数类型定义
 *
 * 用户可以通过设置此类型的回调函数来处理窗口事件
 *
 * @param eventType 事件类型
 * @param windowInfo 相关窗口的信息
 */
using WindowEventCallback = std::function<void(WindowEventType eventType, const WindowInfo& windowInfo)>;

/**
 * @brief 窗口监控工具类 - 核心监控逻辑
 *
 * 这个类专注于窗口事件的监控和管理，使用 Windows 事件钩子来检测
 * 应用程序窗口的打开和关闭事件。所有窗口操作相关的工具函数都
 * 委托给 WindowUtils 类处理。
 *
 * @note 该类使用单例模式，同时只能有一个实例运行
 * @warning 必须在主线程中使用，并需要消息循环来接收事件
 */
class WindowMonitorTool {
public:
    /**
     * @brief 构造函数
     *
     * 初始化监控工具，设置单例实例指针
     */
    WindowMonitorTool();

    /**
     * @brief 析构函数
     *
     * 自动停止监控并清理资源
     */
    ~WindowMonitorTool();

    // 禁用拷贝构造和赋值操作 - 确保单例模式
    WindowMonitorTool(const WindowMonitorTool&) = delete;
    WindowMonitorTool& operator=(const WindowMonitorTool&) = delete;

    /**
     * @brief 设置窗口事件回调函数
     *
     * 设置当检测到窗口事件时要调用的回调函数
     *
     * @param callback 回调函数，接收事件类型和窗口信息
     */
    void SetEventCallback(const WindowEventCallback& callback);

    /**
     * @brief 启动窗口监控
     *
     * 开始监控系统中的窗口事件。可选择是否枚举当前已存在的窗口。
     *
     * @param enumerateExistingWindows 是否枚举当前已存在的窗口并触发 OPENED 事件
     * @return bool 成功启动返回 true，失败返回 false
     *
     * @note 需要在主线程中调用，并且需要消息循环来接收事件
     */
    bool Start(bool enumerateExistingWindows = false);

    /**
     * @brief 停止窗口监控
     *
     * 停止监控并清理所有相关资源
     */
    void Stop();

    /**
     * @brief 检查监控是否正在运行
     *
     * @return bool 正在运行返回 true，否则返回 false
     */
    bool IsRunning() const;

    /**
     * @brief 获取当前跟踪的窗口数量
     *
     * @return size_t 当前正在跟踪的窗口数量
     */
    size_t GetTrackedWindowCount() const;

private:
    HWINEVENTHOOK hWinEventHook;                    ///< Windows 事件钩子句柄
    std::unordered_set<HWND> trackedWindows;       ///< 当前跟踪的窗口集合
    WindowEventCallback eventCallback;             ///< 用户设置的事件回调函数

    static WindowMonitorTool* instance;            ///< 单例实例指针

    /**
     * @brief 处理窗口事件
     *
     * 内部方法，处理从 Windows 事件钩子接收到的窗口事件
     *
     * @param event Windows 事件类型
     * @param hwnd 相关窗口句柄
     */
    void OnWindowEvent(DWORD event, HWND hwnd);

    /**
     * @brief Windows 事件钩子回调函数
     *
     * 静态回调函数，由 Windows 系统调用以通知窗口事件
     *
     * @param hWinEventHook 事件钩子句柄
     * @param event 事件类型
     * @param hwnd 相关窗口句柄
     * @param idObject 对象标识符
     * @param idChild 子对象标识符
     * @param dwEventThread 事件线程ID
     * @param dwmsEventTime 事件时间戳
     */
    static VOID CALLBACK WinEventProc(
        HWINEVENTHOOK hWinEventHook,
        DWORD event,
        HWND hwnd,
        LONG idObject,
        LONG idChild,
        DWORD dwEventThread,
        DWORD dwmsEventTime
    );

    /**
     * @brief 枚举现有窗口的回调函数
     *
     * 与 EnumWindows API 配合使用的回调函数，用于在启动时
     * 发现并报告所有当前已存在的应用程序窗口
     *
     * @param hwnd 当前被枚举的窗口句柄
     * @param lParam 用户定义的参数（WindowMonitorTool 实例指针）
     * @return BOOL 返回 TRUE 继续枚举，FALSE 停止枚举
     */
    static BOOL CALLBACK EnumWindowsProc(HWND hwnd, LPARAM lParam);
};
