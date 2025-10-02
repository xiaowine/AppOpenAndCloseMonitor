#pragma once
#include <windows.h>
#include <string>
#include <vector>

/**
 * @brief 窗口工具类 - 提供窗口相关的实用函数
 *
 * 这是一个纯静态工具类，包含了所有与窗口操作相关的功能函数。
 * 主要用于获取窗口信息、检查窗口状态和过滤窗口类型。
 *
 * @note 该类不能被实例化，所有方法都是静态的
 */
class WindowUtils {
public:
    /**
     * @brief 获取窗口标题
     *
     * 获取指定窗口的标题文本，自动处理 Unicode 到 UTF-8 的转换
     *
     * @param hwnd 窗口句柄
     * @return std::string 窗口标题的 UTF-8 字符串，如果窗口没有标题则返回空字符串
     */
    static std::string GetWindowTitle(HWND hwnd);

    /**
     * @brief 获取窗口类名
     *
     * 获取指定窗口的类名，用于识别窗口类型
     *
     * @param hwnd 窗口句柄
     * @return std::string 窗口类名，最大长度为 255 个字符
     */
    static std::string GetWindowClassName(HWND hwnd);

    /**
     * @brief 检查窗口是否为用户可交互的应用程序窗口
     *
     * 这是主要的窗口过滤函数，用于判断一个窗口是否应该被监控。
     * 会过滤掉系统窗口、工具窗口、子窗口等非用户应用程序窗口。
     *
     * @param hwnd 窗口句柄
     * @return bool 如果是可交互的应用程序窗口返回 true，否则返回 false
     */
    static bool IsInteractableWindow(HWND hwnd);

    /**
     * @brief 检查窗口句柄是否有效
     *
     * 调用 Windows API IsWindow() 检查窗口句柄的有效性
     *
     * @param hwnd 窗口句柄
     * @return bool 窗口有效返回 true，否则返回 false
     */
    static bool IsValidWindow(HWND hwnd);

    /**
     * @brief 检查窗口是否可见且有效
     *
     * 同时检查窗口的有效性和可见性
     *
     * @param hwnd 窗口句柄
     * @return bool 窗口有效且可见返回 true，否则返回 false
     */
    static bool IsWindowVisibleAndValid(HWND hwnd);

    /**
     * @brief 检查是否为顶级窗口
     *
     * 判断窗口是否为顶级窗口（没有父窗口）
     *
     * @param hwnd 窗口句柄
     * @return bool 是顶级窗口返回 true，否则返回 false
     */
    static bool IsTopLevelWindow(HWND hwnd);

    /**
     * @brief 检查是否为工具窗口
     *
     * 检查窗口是否具有 WS_EX_TOOLWINDOW 扩展样式，
     * 工具窗口通常不应该被当作普通应用程序窗口
     *
     * @param hwnd 窗口句柄
     * @return bool 是工具窗口返回 true，否则返回 false
     */
    static bool IsToolWindow(HWND hwnd);

    /**
     * @brief 检查窗口是否有标题栏或为应用程序窗口
     *
     * 检查窗口是否具有标题栏（WS_CAPTION）或者是应用程序窗口（WS_EX_APPWINDOW）
     *
     * @param hwnd 窗口句柄
     * @return bool 有标题栏或为应用程序窗口返回 true，否则返回 false
     */
    static bool HasCaptionOrAppWindow(HWND hwnd);

private:
    // 禁用构造函数 - 纯静态工具类，不允许实例化
    WindowUtils() = delete;
    ~WindowUtils() = delete;
    WindowUtils(const WindowUtils&) = delete;
    WindowUtils& operator=(const WindowUtils&) = delete;
};
