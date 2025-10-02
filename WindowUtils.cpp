#include "WindowUtils.h"

/**
 * @brief 获取窗口标题的 UTF-8 字符串
 *
 * 该函数首先获取窗口标题的 Unicode 文本，然后将其转换为 UTF-8 编码。
 * 这样可以正确处理包含非ASCII字符的窗口标题。
 *
 * @param hwnd 目标窗口的句柄
 * @return 窗口标题的 UTF-8 字符串，如果窗口没有标题则返回空字符串
 */
std::string WindowUtils::GetWindowTitle(HWND hwnd) {
    // 获取窗口标题的长度（Unicode 字符数）
    const int length = GetWindowTextLengthW(hwnd);
    if (length == 0) {
        return "";  // 窗口没有标题
    }

    // 分配缓冲区存储 Unicode 标题文本（+1 用于null终止符）
    std::vector<wchar_t> title(length + 1);
    GetWindowTextW(hwnd, title.data(), length + 1);

    // 计算转换为 UTF-8 所需的字节数
    const int size = WideCharToMultiByte(CP_UTF8, 0, title.data(), -1, nullptr, 0, nullptr, nullptr);

    // 分配 UTF-8 字符串缓冲区（-1 是因为 size 包含了null终止符）
    std::string utf8Title(size - 1, 0);

    // 执行 Unicode 到 UTF-8 的转换
    WideCharToMultiByte(CP_UTF8, 0, title.data(), -1, &utf8Title[0], size, nullptr, nullptr);

    return utf8Title;
}

/**
 * @brief 获取窗口的类名
 *
 * 窗口类名是用于标识窗口类型的字符串，对于过滤特定类型的窗口很有用。
 *
 * @param hwnd 目标窗口的句柄
 * @return 窗口类名字符串，最大长度为 255 个字符
 */
std::string WindowUtils::GetWindowClassName(HWND hwnd) {
    char className[256] = {};  // 初始化为全零
    GetClassNameA(hwnd, className, sizeof(className));
    return className;
}

/**
 * @brief 检查窗口句柄的有效性
 *
 * 简单封装 Windows API IsWindow() 函数，用于检查窗口句柄是否仍然有效。
 *
 * @param hwnd 要检查的窗口句柄
 * @return 如果窗口句柄有效返回 true，否则返回 false
 */
bool WindowUtils::IsValidWindow(HWND hwnd) {
    return IsWindow(hwnd);
}

/**
 * @brief 检查窗口是否既有效又可见
 *
 * 结合窗口有效性和可见性检查，过滤掉隐藏的或无效的窗口。
 *
 * @param hwnd 要检查的窗口句柄
 * @return 窗口有效且可见返回 true，否则返回 false
 */
bool WindowUtils::IsWindowVisibleAndValid(HWND hwnd) {
    return IsValidWindow(hwnd) && IsWindowVisible(hwnd);
}

/**
 * @brief 检查是否为顶级窗口
 *
 * 顶级窗口是指没有父窗口的窗口。子窗口或控件窗口通常不是我们要监控的目标。
 *
 * @param hwnd 要检查的窗口句柄
 * @return 如果是顶级窗口（没有父窗口）返回 true，否则返回 false
 */
bool WindowUtils::IsTopLevelWindow(HWND hwnd) {
    return GetParent(hwnd) == nullptr;
}

/**
 * @brief 检查是否为工具窗口
 *
 * 工具窗口（如工具栏、浮动面板等）通常具有 WS_EX_TOOLWINDOW 扩展样式。
 * 这类窗口一般不应该被当作普通的应用程序窗口来处理。
 *
 * @param hwnd 要检查的窗口句柄
 * @return 如果是工具窗口返回 true，否则返回 false
 */
bool WindowUtils::IsToolWindow(HWND hwnd) {
    const LONG exStyle = GetWindowLong(hwnd, GWL_EXSTYLE);
    return (exStyle & WS_EX_TOOLWINDOW) != 0;
}

/**
 * @brief 检查窗口是否有标题栏或被标记为应用程序窗口
 *
 * 应用程序窗口通常具有以下特征之一：
 * - WS_CAPTION: 有标题栏的窗口
 * - WS_EX_APPWINDOW: 明确标记为应用程序窗口的扩展样式
 *
 * @param hwnd 要检查的窗口句柄
 * @return 如果有标题栏或为应用程序窗口返回 true，否则返回 false
 */
bool WindowUtils::HasCaptionOrAppWindow(HWND hwnd) {
    const LONG style = GetWindowLong(hwnd, GWL_STYLE);      // 获取窗口样式
    const LONG exStyle = GetWindowLong(hwnd, GWL_EXSTYLE);  // 获取扩展样式

    const bool hasCaption = (style & WS_CAPTION) != 0;        // 检查是否有标题栏
    const bool isAppWindow = (exStyle & WS_EX_APPWINDOW) != 0; // 检查是否为应用程序窗口

    return hasCaption || isAppWindow;
}

/**
 * @brief 判断窗口是否为用户可交互的应用程序窗口
 *
 * 这是主要的窗口过滤函数，用于确定一个窗口是否应该被监控系统跟踪。
 * 该函数会依次进行以下检查：
 * 1. 窗口必须有效且可见
 * 2. 不能是工具窗口
 * 3. 必须是顶级窗口（非子窗口）
 * 4. 必须有标题栏或被标记为应用程序窗口
 *
 * 通过这些条件，可以有效过滤掉系统窗口、控件、工具栏等，
 * 只保留真正的用户应用程序窗口。
 *
 * @param hwnd 要检查的窗口句柄
 * @return 如果是可交互的应用程序窗口返回 true，否则返回 false
 */
bool WindowUtils::IsInteractableWindow(HWND hwnd) {
    // 第一步：基本有效性检查 - 窗口必须有效且可见
    if (!IsWindowVisibleAndValid(hwnd)) {
        return false;
    }

    // 第二步：过滤掉工具窗口 - 工具栏、浮动面板等
    if (IsToolWindow(hwnd)) {
        return false;
    }

    // 第三步：必须是顶级窗口 - 过滤掉子窗口和控件
    if (!IsTopLevelWindow(hwnd)) {
        return false;
    }

    // 第四步：检查窗口是否有标题栏或者是应用程序窗口
    // 这有助于识别真正的应用程序主窗口
    if (!HasCaptionOrAppWindow(hwnd)) {
        return false;
    }

    // 通过所有检查，认为这是一个可交互的应用程序窗口
    return true;
}
