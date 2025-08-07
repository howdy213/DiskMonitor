# DiskMonitor

## 项目介绍

一个用于监控Windows系统中磁盘文件变化和设备插拔的工具，支持监控指定磁盘或排除特定磁盘，并能实时显示文件系统事件。

## 编译环境

Visual Studio 2022

## 使用方法

DiskMonitor [选项] [盘符]
- 无选项：监控所有可用磁盘
- `-include [盘符]`：仅监控指定的磁盘
- `-exclude [盘符]`：监控除指定磁盘外的所有磁盘

- 多个盘符直接拼接（如`CD`表示C盘和D盘）

## 版本内容更新

###### v1.0.0

1.实现基本功能

## 许可证

[APACHE LICENSE, VERSION 2.0](https://www.apache.org/licenses/LICENSE-2.0)