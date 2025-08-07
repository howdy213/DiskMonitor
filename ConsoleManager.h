#ifndef CONSOLEMANAGER_H
#define CONSOLEMANAGER_H

#include <string>
#include <Windows.h>

class DeviceMonitor; // 前向声明

class ConsoleManager {
private:
    DWORD m_mainThreadId; // 主线程 ID
    HANDLE m_consoleThread; // 控制台输入线程
    DeviceMonitor* m_diskMonitor = nullptr; // 关联的设备监控管理器
public:
    ConsoleManager(DeviceMonitor* diskMonitor);
    ~ConsoleManager();

    // 初始化控制台（支持宽字符）
    void InitConsole();

    // 主线程 ID 管理
    void SetMainThreadId(DWORD id);
    DWORD GetMainThreadId();

    DeviceMonitor* GetDiskMonitor();

    // 启动控制台输入线程
    void StartConsoleThread();

    // 停止控制台线程
    void StopConsoleThread();
};

// 控制台输入线程函数（全局）
DWORD WINAPI ConsoleInputThread(LPVOID lpParam);

#endif // CONSOLEMANAGER_H
