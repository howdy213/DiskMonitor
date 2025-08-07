#ifndef DEVICEUTILS_H
#define DEVICEUTILS_H

#include <Windows.h>
#include <string>
#include <vector>
#include <map>

namespace DeviceUtils {
    // 根路径（如E:\\）
    std::wstring RootPath(wchar_t driveLetter);

    // 解析USB存储设备路径
    std::wstring ParseUsbStoragePath(const std::wstring& inputPath);

    // 判断两个设备实例ID是否相似
    bool IsSimilarInstanceId(const std::wstring& id1, const std::wstring& id2);

    // 从设备实例ID获取盘符
    bool DeviceInstanceIdToDriveLetter(const std::wstring& targetInstanceIdRaw, std::wstring& driveLetter);

    // 获取卷信息
    std::map<std::wstring, std::wstring> GetVolumeInfo();

    // 获取卷的路径列表
    std::vector<std::wstring> GetVolumePaths(const std::wstring& volumeName);

    // GUID转换为字符串
    std::wstring GUIDToString(GUID guid);

    // 从DOS设备名获取盘符
    std::wstring FromDosName(const std::wstring& dosName);

    // 获取DOS设备名
    std::wstring GetDosName(const std::wstring& letter);

    // 从盘符获取设备实例ID
    std::wstring GetInstanceId(const std::wstring& letter);

    // 从设备实例ID获取盘符
    std::wstring FromInstanceId(const std::wstring& deviceInstanceId);

    // 判断是否为可移动驱动器
    bool IsRemovableDrive(wchar_t driveLetter);
}

#endif // DEVICEUTILS_H
