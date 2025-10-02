#include <iostream>
#include <ctime>
#include <memory>
#include "WindowMonitorTool.h"

// 控制台信号处理函数
BOOL WINAPI ConsoleHandler(DWORD signal)
{
    if (signal == CTRL_C_EVENT)
    {
        std::cout << "\nReceived Ctrl+C, shutting down..." << std::endl;
        PostQuitMessage(0);
        return TRUE;
    }
    return FALSE;
}

// 窗口事件回调函数
void OnWindowEvent(WindowEventType eventType, const WindowInfo& windowInfo)
{
    switch (eventType)
    {
    case WindowEventType::OPENED:
        std::cout << "[OPENED] Application detected:" << std::endl;
        std::cout << "  HWND: 0x" << std::hex << reinterpret_cast<uintptr_t>(windowInfo.hwnd) << std::dec << std::endl;
        std::cout << "  Title: " << windowInfo.title << std::endl;
        std::cout << "  Class: " << windowInfo.className << std::endl;
        std::cout << std::endl;
        break;

    case WindowEventType::CLOSED_DESTROY:
        std::cout << "[CLOSED] Application closed via DESTROY:" << std::endl;
        std::cout << "  HWND: 0x" << std::hex << reinterpret_cast<uintptr_t>(windowInfo.hwnd) << std::dec << std::endl;
        std::cout << "  Title: " << windowInfo.title << std::endl;
        std::cout << "  Class: " << windowInfo.className << std::endl;
        std::cout << std::endl;
        break;

    case WindowEventType::CLOSED_HIDE:
        std::cout << "[CLOSED] Application closed via HIDE:" << std::endl;
        std::cout << "  HWND: 0x" << std::hex << reinterpret_cast<uintptr_t>(windowInfo.hwnd) << std::dec << std::endl;
        std::cout << "  Title: " << windowInfo.title << std::endl;
        std::cout << "  Class: " << windowInfo.className << std::endl;
        std::cout << std::endl;
        break;
    }
}

int main()
{
    std::cout << "Window Monitor Tool Example" << std::endl;
    std::cout << std::endl;
    std::cout << "This program demonstrates the WindowMonitorTool usage:" << std::endl;
    std::cout << "1. EVENT_OBJECT_DESTROY events (normal window closing)" << std::endl;
    std::cout << "2. EVENT_OBJECT_HIDE events (some apps hide instead of destroy)" << std::endl;
    std::cout << "Press Ctrl+C to exit." << std::endl;
    std::cout << std::endl;

    // 设置控制台信号处理
    if (!SetConsoleCtrlHandler(ConsoleHandler, TRUE))
    {
        std::cerr << "Warning: Could not set control handler" << std::endl;
    }

    // 创建窗口监控工具实例
    const auto monitor = std::make_unique<WindowMonitorTool>();

    // 设置事件回调函数
    monitor->SetEventCallback(OnWindowEvent);

    // 启动监控（第二个参数为true表示枚举当前已存在的窗口）
    if (!monitor->Start(false))
    {
        std::cerr << "Failed to start window monitoring" << std::endl;
        return 1;
    }

    std::cout << "Window monitoring started. Waiting for window events..." << std::endl;
    std::cout << std::endl;

    // 消息循环
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    // 停止监控（析构函数会自动调用，但这里显式调用以确保清理）
    monitor->Stop();

    std::cout << "Program terminated." << std::endl;
    return 0;
}
