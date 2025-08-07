#ifndef WINDOWMANAGER_H
#define WINDOWMANAGER_H

#include <Windows.h>
#include <Dbt.h>
#include <memory>

// 存储卷设备接口GUID
DEFINE_GUID(GUID_DEVINTERFACE_VOLUME, 0x53f5630d, 0xb6bf, 0x11d0, 0x94, 0xf2, 0x00, 0xa0, 0xc9, 0x1e, 0xfb, 0x8b);

class DeviceMonitor;

class WindowManager {
private:
    HWND m_hwnd;                    // 窗口句柄
    HDEVNOTIFY m_hDeviceNotify;     // 设备通知句柄
    DeviceMonitor* m_diskMonitor;   // 关联的设备监控管理器

    // 窗口过程（静态回调）
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

public:
    WindowManager(DeviceMonitor* diskMonitor);
    ~WindowManager();

    // 初始化窗口和设备通知
    void InitDeviceNotification();

    // 注销设备通知
    void UnregisterDeviceNotification();

    // 获取窗口句柄
    HWND GetHwnd() const { return m_hwnd; }
};

#endif // WINDOWMANAGER_H
