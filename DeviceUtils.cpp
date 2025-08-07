#include "DeviceUtils.h"
#include <algorithm>
#include <cctype>
#include <cfgmgr32.h>
#include <devguid.h>
#include <initguid.h>
#include <iostream>
#include <map>
#include <ntdddisk.h>
#include <setupapi.h>
#include <Shlwapi.h>

using namespace std;
#pragma comment(lib, "setupapi.lib")
#pragma comment(lib, "Shlwapi.lib")

namespace DeviceUtils {
	std::wstring RootPath(wchar_t driveLetter)
	{
		std::wstring path;
		path += driveLetter;
		path += L":\\";
		return path;
	}

	wstring ParseUsbStoragePath(const wstring& inputPath) {
		size_t usbstorPos = inputPath.find(L"USBSTOR");
		size_t storagePos = inputPath.find(L"STORAGE");

		if (usbstorPos == wstring::npos && storagePos == wstring::npos) return L"";

		size_t pos = (usbstorPos == wstring::npos ? storagePos : usbstorPos);

		wstring parsed = inputPath.substr(pos);
		replace(parsed.begin(), parsed.end(), L'#', L'\\');

		size_t guidStart = parsed.find(L'{');
		if (guidStart != wstring::npos) {
			parsed = parsed.substr(0, guidStart);
		}

		parsed.erase(find_if(parsed.rbegin(), parsed.rend(),
			[](int c) { return !isspace(c) && c != L'\\'; }).base(), parsed.end());

		transform(parsed.begin(), parsed.end(), parsed.begin(), ::towupper);
		return parsed;
	}

	bool IsSimilarInstanceId(const wstring& id1, const wstring& id2) {
		wstring p1 = ParseUsbStoragePath(id1);
		wstring p2 = ParseUsbStoragePath(id2);
		return !p1.empty() && p1 == p2;
	}

	bool DeviceInstanceIdToDriveLetter(const wstring& targetInstanceIdRaw, wstring& driveLetter) {
		wstring targetInstanceId = ParseUsbStoragePath(targetInstanceIdRaw);

		GUID diskClassGuid = GUID_DEVINTERFACE_DISK;
		HDEVINFO hDevInfo = SetupDiGetClassDevsW(&diskClassGuid, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
		if (hDevInfo == INVALID_HANDLE_VALUE) return false;

		SP_DEVICE_INTERFACE_DATA devInterfaceData = { sizeof(SP_DEVICE_INTERFACE_DATA) };
		DWORD index = 0;
		bool found = false;

		while (SetupDiEnumDeviceInterfaces(hDevInfo, nullptr, &diskClassGuid, index++, &devInterfaceData)) {
			DWORD requiredSize = 0;
			SetupDiGetDeviceInterfaceDetailW(hDevInfo, &devInterfaceData, nullptr, 0, &requiredSize, nullptr);

			vector<BYTE> buffer(requiredSize);
			PSP_DEVICE_INTERFACE_DETAIL_DATA_W devDetail = reinterpret_cast<PSP_DEVICE_INTERFACE_DETAIL_DATA_W>(buffer.data());
			devDetail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);

			if (!SetupDiGetDeviceInterfaceDetailW(hDevInfo, &devInterfaceData, devDetail, requiredSize, nullptr, nullptr))
				continue;

			SP_DEVINFO_DATA devInfoData = { sizeof(SP_DEVINFO_DATA) };
			if (!SetupDiGetDeviceInterfaceDetailW(hDevInfo, &devInterfaceData, devDetail, requiredSize, nullptr, &devInfoData))
				continue;

			wchar_t instanceId[MAX_DEVICE_ID_LEN] = { 0 };
			if (!SetupDiGetDeviceInstanceIdW(hDevInfo, &devInfoData, instanceId, MAX_DEVICE_ID_LEN, nullptr))
				continue;

			if (!IsSimilarInstanceId(instanceId, targetInstanceId))
				continue;

			HANDLE hDevice = CreateFileW(devDetail->DevicePath, 0,
				FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);

			if (hDevice == INVALID_HANDLE_VALUE) continue;

			STORAGE_DEVICE_NUMBER devNumber{};
			DWORD bytesReturned = 0;
			if (!DeviceIoControl(hDevice, IOCTL_STORAGE_GET_DEVICE_NUMBER,
				nullptr, 0, &devNumber, sizeof(devNumber), &bytesReturned, nullptr)) {
				CloseHandle(hDevice);
				continue;
			}
			CloseHandle(hDevice);

			wchar_t logicalDrives[512] = { 0 };
			if (!GetLogicalDriveStringsW(ARRAYSIZE(logicalDrives), logicalDrives)) continue;

			for (wchar_t* drive = logicalDrives; *drive; drive += wcslen(drive) + 1) {
				wchar_t volumePath[7] = L"\\\\.\\?:";
				volumePath[4] = drive[0];

				HANDLE hVol = CreateFileW(volumePath, 0,
					FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
				if (hVol == INVALID_HANDLE_VALUE) continue;

				STORAGE_DEVICE_NUMBER volNumber{};
				if (DeviceIoControl(hVol, IOCTL_STORAGE_GET_DEVICE_NUMBER,
					nullptr, 0, &volNumber, sizeof(volNumber), &bytesReturned, nullptr)) {
					if (volNumber.DeviceNumber == devNumber.DeviceNumber &&
						volNumber.DeviceType == devNumber.DeviceType) {
						driveLetter += drive[0];
						found = true;
						CloseHandle(hVol);
						break;
					}
				}
				CloseHandle(hVol);
			}

			//if (found) break;
		}

		SetupDiDestroyDeviceInfoList(hDevInfo);
		return found;
	}

	map<wstring, wstring> GetVolumeInfo() {
		map<wstring, wstring> info;
		wchar_t volumeName[MAX_PATH] = { 0 };
		HANDLE findHandle = FindFirstVolumeW(volumeName, ARRAYSIZE(volumeName));
		if (findHandle == INVALID_HANDLE_VALUE) return info;

		do {
			size_t len = wcslen(volumeName);
			if (volumeName[len - 1] == L'\\') volumeName[len - 1] = L'\0';

			auto paths = GetVolumePaths(volumeName);
			info[volumeName] = !paths.empty() ? paths[0] : L"";

			volumeName[len - 1] = L'\\'; // restore
		} while (FindNextVolumeW(findHandle, volumeName, ARRAYSIZE(volumeName)));

		FindVolumeClose(findHandle);
		return info;
	}

	vector<wstring> GetVolumePaths(const wstring& volumeName) {
		DWORD len = 0;
		vector<wstring> result;
		if (!GetVolumePathNamesForVolumeNameW(volumeName.c_str(), nullptr, 0, &len) && GetLastError() != ERROR_MORE_DATA)
			return result;

		vector<wchar_t> buffer(len);
		if (!GetVolumePathNamesForVolumeNameW(volumeName.c_str(), buffer.data(), len, &len))
			return result;

		for (wchar_t* p = buffer.data(); *p; p += wcslen(p) + 1) {
			result.emplace_back(p);
		}
		return result;
	}

	wstring GUIDToString(GUID guid) {
		wchar_t buf[64] = { 0 };
		swprintf(buf, 64, L"%08X-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X",
			guid.Data1, guid.Data2, guid.Data3,
			guid.Data4[0], guid.Data4[1], guid.Data4[2], guid.Data4[3],
			guid.Data4[4], guid.Data4[5], guid.Data4[6], guid.Data4[7]);
		return buf;
	}

	wstring FromDosName(const wstring& dosName) {
		wchar_t drives[512] = { 0 };
		if (!GetLogicalDriveStringsW(ARRAYSIZE(drives), drives)) return L"";

		for (wchar_t* p = drives; *p; p += wcslen(p) + 1) {
			wchar_t dosPath[3] = { p[0], L':', L'\0' };
			wchar_t target[MAX_PATH] = { 0 };
			QueryDosDeviceW(dosPath, target, MAX_PATH);
			if (dosName == target) {
				return wstring(p);
			}
		}
		return L"";
	}

	wstring GetDosName(const wstring& letter) {
		wchar_t dosPath[3] = { letter[0], L':', L'\0' };
		wchar_t target[MAX_PATH] = { 0 };
		QueryDosDeviceW(dosPath, target, MAX_PATH);
		return target;
	}

	wstring GetInstanceId(const wstring& letter) {
		wstring fullInstanceId;
		wchar_t driveLetter = letter[0];
		wstring volumePath = L"\\\\.\\" + wstring(1, driveLetter) + L":";

		// 打开卷句柄
		HANDLE hVolume = CreateFileW(
			volumePath.c_str(),
			0,
			FILE_SHARE_READ | FILE_SHARE_WRITE,
			nullptr,
			OPEN_EXISTING,
			0,
			nullptr
		);

		if (hVolume == INVALID_HANDLE_VALUE) {
			wcout << L"无法打开卷: " << volumePath << endl;
			return fullInstanceId;
		}

		// 获取设备号
		STORAGE_DEVICE_NUMBER sdn;
		DWORD bytesReturned = 0;
		if (!DeviceIoControl(
			hVolume,
			IOCTL_STORAGE_GET_DEVICE_NUMBER,
			nullptr,
			0,
			&sdn,
			sizeof(sdn),
			&bytesReturned,
			nullptr)) {
			wcout << L"IOCTL_STORAGE_GET_DEVICE_NUMBER 失败" << endl;
			CloseHandle(hVolume);
			return fullInstanceId;
		}

		CloseHandle(hVolume);

		// 枚举磁盘设备
		GUID diskClassGuid = GUID_DEVINTERFACE_DISK;
		HDEVINFO hDevInfo = SetupDiGetClassDevsW(
			&diskClassGuid,
			nullptr,
			nullptr,
			DIGCF_PRESENT | DIGCF_DEVICEINTERFACE
		);

		if (hDevInfo == INVALID_HANDLE_VALUE) {
			wcout << L"SetupDiGetClassDevsW 失败" << endl;
			return fullInstanceId;
		}

		SP_DEVICE_INTERFACE_DATA devInterfaceData = { sizeof(SP_DEVICE_INTERFACE_DATA) };
		DWORD index = 0;
		BOOL found = FALSE;

		while (SetupDiEnumDeviceInterfaces(hDevInfo, nullptr, &diskClassGuid, index++, &devInterfaceData)) {
			DWORD requiredSize = 0;
			SetupDiGetDeviceInterfaceDetailW(hDevInfo, &devInterfaceData, nullptr, 0, &requiredSize, nullptr);

			vector<BYTE> buffer(requiredSize);
			PSP_DEVICE_INTERFACE_DETAIL_DATA_W devDetail = reinterpret_cast<PSP_DEVICE_INTERFACE_DETAIL_DATA_W>(buffer.data());
			devDetail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);

			if (SetupDiGetDeviceInterfaceDetailW(hDevInfo, &devInterfaceData, devDetail, requiredSize, nullptr, nullptr)) {
				HANDLE hDevice = CreateFileW(
					devDetail->DevicePath,
					0,
					FILE_SHARE_READ | FILE_SHARE_WRITE,
					nullptr,
					OPEN_EXISTING,
					0,
					nullptr
				);

				if (hDevice != INVALID_HANDLE_VALUE) {
					STORAGE_DEVICE_NUMBER devNumber;
					if (DeviceIoControl(
						hDevice,
						IOCTL_STORAGE_GET_DEVICE_NUMBER,
						nullptr,
						0,
						&devNumber,
						sizeof(devNumber),
						&bytesReturned,
						nullptr)) {

						if (devNumber.DeviceNumber == sdn.DeviceNumber &&
							devNumber.DeviceType == sdn.DeviceType) {

							// 获取设备实例 ID
							SP_DEVINFO_DATA devInfoData = { sizeof(SP_DEVINFO_DATA) };
							if (SetupDiEnumDeviceInfo(hDevInfo, index - 1, &devInfoData)) {
								wchar_t instanceId[MAX_DEVICE_ID_LEN];
								if (SetupDiGetDeviceInstanceIdW(
									hDevInfo,
									&devInfoData,
									instanceId,
									MAX_DEVICE_ID_LEN,
									nullptr)) {

									fullInstanceId = L"\\\\?\\" + wstring(instanceId);
									found = TRUE;
								}
							}
						}
					}
					CloseHandle(hDevice);
				}
			}
		}

		if (!found) {
			wcout << L"未找到对应的设备实例 ID。" << endl;
		}

		SetupDiDestroyDeviceInfoList(hDevInfo);
		return fullInstanceId;
	}

	wstring FromInstanceId(const wstring& deviceInstanceId) {
		wstring driveLetter = L"";
		DeviceInstanceIdToDriveLetter(deviceInstanceId, driveLetter);
		return driveLetter;
	}

	bool IsRemovableDrive(wchar_t driveLetter) {
		// 构建卷设备路径（如 "\\\\.\\E:"）
		wchar_t volumeName[8] = L"\\\\.\\X:";
		volumeName[4] = driveLetter;  // 替换X为目标盘符

		// 打开卷设备（无需读写权限，仅查询属性）
		HANDLE hVolume = CreateFileW(volumeName,
			0,  // 不需要访问权限
			FILE_SHARE_READ | FILE_SHARE_WRITE,
			NULL,
			OPEN_EXISTING,
			0,  // 无需特殊标志
			NULL);
		if (hVolume == INVALID_HANDLE_VALUE) {
			return false;
		}

		// 构造存储设备属性查询
		STORAGE_PROPERTY_QUERY query = {};
		query.PropertyId = StorageDeviceProperty;  // 查询设备属性
		query.QueryType = PropertyStandardQuery;   // 标准查询

		// 查询设备描述符
		STORAGE_DEVICE_DESCRIPTOR devDesc = {};
		devDesc.Size = sizeof(STORAGE_DEVICE_DESCRIPTOR); 
		DWORD bytesReturned = 0;
		BOOL result = DeviceIoControl(
			hVolume,
			IOCTL_STORAGE_QUERY_PROPERTY,  // 存储设备查询控制码
			&query,
			sizeof(query),
			&devDesc,
			sizeof(devDesc),
			&bytesReturned,
			NULL
		);

		CloseHandle(hVolume);

		// 判断是否为USB总线设备
		return result && (devDesc.BusType == BusTypeUsb);
	}

} // namespace DeviceUtils
