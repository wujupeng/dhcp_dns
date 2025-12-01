# HTKIS DHCP & DNS Server v1.0 (Codename 009)

## 简介 (Introduction)
HTKIS DHCP & DNS Server 是一款轻量级、跨平台的网络基础设施服务软件。
核心服务采用 C 语言编写，保证高效稳定的网络处理能力；管理端采用 C# WinForms 编写，提供美观便捷的图形化配置界面。

## 功能特性 (Features)
1. **多网卡支持**：启动时自动检测并列出系统中的网络接口，支持指定网卡绑定服务。
2. **DHCP 服务**：
   - 支持自定义 IP 地址池范围。
   - 支持自定义子网掩码、网关、DNS 服务器地址。
   - 支持自定义租约时间。
3. **DNS 服务**：
   - 支持自定义 A 记录解析。
   - 支持泛域名解析（不区分大小写）。
   - 支持动态加载记录文件，无需重启服务即可生效（部分场景）。
4. **图形化管理**：
   - 实时日志监控（黑客风格控制台）。
   - 可视化服务状态指示。
   - 表格化管理 DNS 记录。

## 目录结构 (Directory Structure)
- `htkis_server.exe` : 核心后端服务程序 (C语言编译)。
- `HtkisServerGUI.exe` : 图形化管理界面 (C#编译)。
- `dhcp_config.txt` : DHCP 配置文件。
- `dns_records.txt` : DNS 解析记录文件。
- `docs/` : 说明文档。

## 快速开始 (Quick Start)
1. 双击运行 `HtkisServerGUI.exe`。
2. 在 "Dashboard" 页面选择要服务的网络接口 (Network Interface)。
3. 切换到 "DHCP Settings" 页面配置您的网络参数（或保持默认）。
4. 切换到 "DNS Records" 页面添加您需要的域名解析记录。
5. 回到 "Dashboard" 点击 "Start Service" 按钮。
6. 观察下方日志窗口，确认服务启动成功。

## 编译指南 (Build Instructions)
### 1. C 后端
需要安装 Visual Studio (MSVC) 或 GCC。
```cmd
build_msvc.bat
```

### 2. C# 前端
需要安装 .NET SDK。
```cmd
cd gui/HtkisServerGUI
dotnet build
```
