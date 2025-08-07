#ifndef DISKMONITOR_H
#define DISKMONITOR_H
#include <Windows.h>

#include <Dbt.h>
#include <fileapi.h>
#include <mutex>
#include <string>

// 单个磁盘监控类（负责监控单个磁盘的文件系统变化）
class DiskMonitor {
private:
	// 设备信息成员变量
	wchar_t m_driveLetter = L'\0';           // 盘符
	std::wstring m_deviceName = L"";         // 设备DOS名称（如\Device\HarddiskVolumeX）
	std::wstring m_volumePathName = L"";     // 挂载点（如E:\）
	std::wstring m_instanceId;               // 设备实例ID
	FILETIME m_insertionTime = {};           // 插入时间
	UINT m_driveType = 0;                    // 设备类型（2=可移动，3=固定）
	bool m_isRemovable = true;               // 是否为USB设备
	HANDLE m_hDevice = INVALID_HANDLE_VALUE; // 设备句柄
	HANDLE m_hDir = INVALID_HANDLE_VALUE;    // 目录句柄
	HANDLE m_hThread = nullptr;              // 监控线程句柄
	HANDLE m_hQuitEvent = nullptr;           // 退出事件句柄
	HDEVNOTIFY m_hNotify = nullptr;          // 设备通知句柄
	std::mutex m_mutex;                      // 线程安全锁
	bool m_isMonitoring = false;             // 监控状态
	PDEV_BROADCAST_HANDLE m_pDevHandle = nullptr;

	// 监控线程函数（静态回调）
	static DWORD WINAPI MonitorThread(LPVOID lpParam);

	// 实际监控逻辑
	DWORD DoMonitor();

	// 处理文件变化通知
	void HandleFileNotify(PFILE_NOTIFY_INFORMATION pNotify);

public:
	// 构造函数
	DiskMonitor() = default;  

	// 析构函数
	~DiskMonitor();  

	// 从盘符初始化设备信息
	bool FromDeviceLetter(wchar_t driveLetter);

	// 启动监控
	bool StartMonitoring();

	// 停止监控
	void StopMonitoring();

	// 设备信息访问方法
	wchar_t GetDriveLetter() const { return m_driveLetter; }
	void SetDriveLetter(wchar_t letter) { m_driveLetter = letter; }

	UINT GetDriveTypeInfo() const { return m_driveType; }
	void SetDriveType(UINT type) { m_driveType = type; }

	void SetIsRemovable(bool isRemovable) { m_isRemovable = isRemovable; }
	bool IsRemovable() const { return m_isRemovable; }

	PDEV_BROADCAST_HANDLE GetDevHandle() const { return m_pDevHandle; }
	void SetDevHandle(PDEV_BROADCAST_HANDLE handle) { m_pDevHandle = handle; }

	HDEVNOTIFY GetNotifyHandle() const { return m_hNotify; }
	void SetNotifyHandle(HDEVNOTIFY hNotify) { m_hNotify = hNotify; }

	FILETIME GetInsertionTime() const { return m_insertionTime; }
	void SetInsertionTime(const FILETIME& time) { m_insertionTime = time; }

	std::wstring GetInstanceId() const { return m_instanceId; }
	void SetInstanceId(const std::wstring& id) { m_instanceId = id; }

	// 设备句柄管理
	HANDLE GetDeviceHandle() const { return m_hDevice; }
	void SetDeviceHandle(HANDLE hDevice) { m_hDevice = hDevice; }

	// 监控相关访问方法
	std::wstring GetDeviceName() const { return m_deviceName; }
	std::wstring GetVolumePathName() const { return m_volumePathName; }
	bool IsMonitoring() const { return m_isMonitoring; }
};

#endif // DISKMONITOR_H
