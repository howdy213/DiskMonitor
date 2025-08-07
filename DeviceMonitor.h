#ifndef DEVICEMONITOR_H
#define DEVICEMONITOR_H

#include "DiskMonitor.h"
#include "WindowManager.h"
#include <Windows.h>
#include <Dbt.h>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

// 设备监控管理器（负责管理多个磁盘监控实例和设备事件）
class DeviceMonitor {
public:
    DeviceMonitor();  
    ~DeviceMonitor();  
    enum SpecifiedMode { SM_ALL = 0, SM_INCLUDE, SM_EXCLUDE };

    // 启动监控
    bool StartMonitor(std::wstring driveLetters, SpecifiedMode specifiedMode = SM_INCLUDE);

    // 停止所有监控
    void StopMonitor();

    // 检查磁盘是否已在监控
    bool IsDiskMonitored(wchar_t driveLetter);

    // 获取固定磁盘列表
    std::wstring GetFixedDrives();

    // 获取可移动磁盘列表
    std::wstring GetRemovableDrives();

private:
    friend class WindowManager;
    bool m_stopWork;
    SpecifiedMode m_specifiedMode = SM_ALL;
    std::wstring m_specifiedDisk; // 目标盘符字符串
    std::unique_ptr<WindowManager> m_windowManager;
    std::vector<std::shared_ptr<DiskMonitor>> m_devices;
    std::mutex m_devicesMutex;

    // 设备事件处理
    BOOL HandleDeviceChange(UINT eventType, LPARAM lParam);
    BOOL OnDeviceArrival(LPARAM lParam);       // 设备插入
    BOOL OnDeviceQueryRemove(LPARAM lParam);   // 设备弹出请求
    BOOL OnDeviceRemoved(LPARAM lParam);       // 设备移除

    // 枚举当前所有盘符
    std::wstring GetCurrentDrives();

    // 根据句柄查找设备
    std::shared_ptr<DiskMonitor> FindDeviceByHandleInDev(PDEV_BROADCAST_HANDLE pDevHandle);  

    // 注册可移动设备通知
    HDEVNOTIFY RegisterRemovableDeviceNotification(wchar_t driveLetter, std::shared_ptr<DiskMonitor> device);  

    // 初始化监控
    void InitAllDisksMonitoring();
    bool InitSingleDiskMonitoring(wchar_t driveLetter);

    // 停止监控
    void UninitAllDisksMonitoring();
    void UninitSingleDevice(const std::shared_ptr<DiskMonitor>& device, bool removeFromList = true);  

    // 判断是否需要监控指定盘符
    bool NeedMonitor(wchar_t driveLetter);

    // 异步处理函数
    static DWORD WINAPI AsyncPostQueryRemoveHandler(LPVOID lpParam);
};

#endif // DEVICEMONITOR_H
