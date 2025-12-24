# HTKIS DHCP & DNS Server v1.3

## 简介 (Introduction)
HTKIS DHCP & DNS Server 是一款轻量级、跨平台的网络基础设施服务软件，旨在为局域网环境提供快速部署的 DHCP 和 DNS 服务。
核心服务采用 C 语言编写，保证高效稳定的网络处理能力；管理端采用 C# WinForms 编写，提供美观便捷的图形化配置界面。

**当前版本**: v1.3 (Codename 011)

## 功能特性 (Features)
1. **多网卡支持**：启动时自动检测并列出系统中的网络接口，支持指定网卡绑定服务。
2. **DHCP 服务**：
   - 支持自定义 IP 地址池范围 (Start IP - End IP)。
   - 支持自定义子网掩码、网关、DNS 服务器地址。
   - 支持自定义租约时间。
3. **DNS 服务**：
   - 支持自定义 A 记录解析。
   - **安全增强**：默认禁用递归解析，仅解析本地配置的域名，防止 DNS 放大攻击。
   - 支持泛域名解析（不区分大小写）。
   - 支持动态加载记录文件。
4. **图形化管理**：
   - **最小化到托盘**：支持最小化到系统托盘运行，保持桌面整洁。
   - 实时日志监控（黑客风格控制台）。
   - 可视化服务状态指示。
   - 表格化管理 DNS 记录。
5. **部署方式**：
   - 提供标准 Windows 安装包（支持控制面板卸载）。
   - 提供绿色便携版（解压即用）。

## 目录结构 (Directory Structure)
- `HtkisServerGUI.exe` : 图形化管理界面 (C#编译)。
- `htkis_server.exe` : 核心后端服务程序 (C语言编译)。
- `dhcp_config.txt` : DHCP 配置文件。
- `dns_records.txt` : DNS 解析记录文件。
- `docs/` : 说明文档与教程。

## 快速开始 (Quick Start)
1. **安装/解压**：运行安装包或解压便携版压缩包。
2. **运行**：双击桌面图标或 `HtkisServerGUI.exe`。
3. **选择网卡**：在 "Dashboard" 页面选择要服务的网络接口 (Network Interface)。
4. **配置 DHCP**：切换到 "DHCP Settings" 页面配置您的网络参数（推荐先保持默认进行测试）。
5. **配置 DNS**：切换到 "DNS Records" 页面添加您需要的内部域名解析记录。
6. **启动服务**：回到 "Dashboard" 点击 "Start Service" 按钮。
7. **后台运行**：点击窗口右上角的最小化按钮 `-`，程序将隐藏到任务栏右下角的系统托盘区继续运行。

## 编译指南 (Build Instructions)
### 1. C 后端
需要安装 C 编译器 (如 GCC 或 MSVC)。
```cmd
# 使用 MSVC
build_msvc.bat
# 或使用 GCC
build.bat
```

### 2. C# 前端
需要安装 .NET SDK。
```cmd
cd gui/HtkisServerGUI
dotnet publish -c Release -o ../../Release_v1.3
```

### 3. 生成安装包
需要安装 Inno Setup 6。
```cmd
"C:\Program Files (x86)\Inno Setup 6\ISCC.exe" setup.iss
```

## 版权信息
Copyright © 2024 HTKIS. All Rights Reserved.
项目地址: https://github.com/wujupeng/dhcp_dns
