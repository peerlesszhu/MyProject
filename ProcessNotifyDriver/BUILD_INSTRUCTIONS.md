# 构建和编译指南

## 环境要求

### 必需软件
1. **Windows Driver Kit (WDK)**
   - 推荐版本: WDK 10 或更高
   - 下载地址: https://docs.microsoft.com/windows-hardware/drivers/download-the-wdk

2. **Visual Studio**
   - 推荐版本: Visual Studio 2019 或 2022
   - 必需组件: C++ 桌面开发、Windows 驱动程序开发

3. **Windows SDK**
   - 通常随 Visual Studio 安装
   - 或独立下载: https://developer.microsoft.com/windows/downloads/windows-sdk

### 可选工具
- **WinDbg** (调试): 包含在 WDK 中
- **DebugView** (日志查看): https://live.sysinternals.com/DebugView.exe
- **OSR Driver Loader** (驱动加载): https://www.osronline.com/article.cfm%5earticle=157.htm

---

## 构建方法

### 方法 1: 使用 Visual Studio (推荐)

#### 步骤 1: 打开项目
1. 启动 Visual Studio
2. 文件 → 打开 → 项目/解决方案
3. 选择 `ProcessNotify.vcxproj`

#### 步骤 2: 配置项目
1. 右键项目 → 属性
2. **配置属性 → 常规**
   - 目标操作系统版本: `Windows 7` (最低兼容)
   - 目标平台: `Desktop`
   - 配置类型: `驱动程序`
   - 驱动程序类型: `WDM`

3. **配置属性 → C/C++ → 常规**
   - 警告级别: `Level4 (/W4)`
   - 将警告视为错误: `是`

4. **配置属性 → 驱动程序设置**
   - 目标操作系统版本: `Windows 7`
   - 目标平台: `Desktop`

#### 步骤 3: 选择构建配置
- **Debug 配置**: 用于开发和调试
  - 包含调试符号
  - 未优化
  - 启用运行时检查

- **Release 配置**: 用于生产部署
  - 优化代码
  - 移除调试信息
  - 更小的文件大小

工具栏选择: `Debug` 或 `Release` + `x64` 或 `Win32`

#### 步骤 4: 构建驱动
- 按 `F7` 或 菜单 → 生成 → 生成解决方案
- 等待编译完成

#### 步骤 5: 查看输出
构建成功后，输出文件位于：
```
ProcessNotifyDriver\x64\Debug\ProcessNotify.sys      (64位调试版)
ProcessNotifyDriver\x64\Release\ProcessNotify.sys    (64位发行版)
ProcessNotifyDriver\Win32\Debug\ProcessNotify.sys    (32位调试版)
ProcessNotifyDriver\Win32\Release\ProcessNotify.sys  (32位发行版)
```

---

### 方法 2: 使用 MSBuild 命令行

#### 打开开发者命令提示符
开始菜单 → Visual Studio 2022 → Developer Command Prompt for VS 2022

#### 构建命令
```cmd
REM 导航到项目目录
cd C:\path\to\ProcessNotifyDriver

REM Debug 64位构建
msbuild ProcessNotify.vcxproj /p:Configuration=Debug /p:Platform=x64

REM Release 64位构建
msbuild ProcessNotify.vcxproj /p:Configuration=Release /p:Platform=x64

REM Debug 32位构建
msbuild ProcessNotify.vcxproj /p:Configuration=Debug /p:Platform=Win32

REM Release 32位构建
msbuild ProcessNotify.vcxproj /p:Configuration=Release /p:Platform=Win32

REM 清理构建输出
msbuild ProcessNotify.vcxproj /t:Clean
```

---

### 方法 3: 使用传统 WDK 构建环境

#### 打开 WDK 构建窗口
开始菜单 → Windows Kits → WDK → Build Environments → 选择目标平台

#### 执行构建
```cmd
cd C:\path\to\ProcessNotifyDriver
build -cZ
```

参数说明：
- `-c`: 清理之前的构建
- `-Z`: 显示进度

---

## 代码签名

### 开发环境（测试签名）

#### 步骤 1: 创建测试证书
```cmd
REM 创建自签名证书
makecert -r -pe -ss PrivateCertStore -n "CN=ProcessNotify Test Certificate" TestCert.cer

REM 将证书安装到受信任的根证书颁发机构
certmgr /add TestCert.cer /s /r localMachine root
certmgr /add TestCert.cer /s /r localMachine trustedpublisher
```

#### 步骤 2: 签名驱动
```cmd
REM 使用 SignTool 签名
signtool sign /s PrivateCertStore /n "ProcessNotify Test Certificate" /t http://timestamp.digicert.com ProcessNotify.sys

REM 验证签名
signtool verify /pa ProcessNotify.sys
```

#### 步骤 3: 启用测试签名模式
```cmd
REM 以管理员身份运行
bcdedit /set testsigning on

REM 重启系统
shutdown /r /t 0
```

### 生产环境（商业签名）

#### 要求
- 从认证的证书颁发机构 (CA) 购买代码签名证书
- 推荐 CA: DigiCert, Sectigo, GlobalSign

#### 签名命令
```cmd
REM 使用 PFX 证书文件签名
signtool sign /f MyCert.pfx /p <password> /t http://timestamp.digicert.com ProcessNotify.sys

REM 使用证书存储中的证书
signtool sign /n "My Company Name" /t http://timestamp.digicert.com ProcessNotify.sys

REM 双重签名 (SHA1 + SHA256)
signtool sign /fd sha1 /t http://timestamp.digicert.com ProcessNotify.sys
signtool sign /as /fd sha256 /tr http://timestamp.digicert.com /td sha256 ProcessNotify.sys
```

---

## 故障排查

### 编译错误

#### 错误: "未找到 ntddk.h"
**原因**: WDK 未正确安装或配置

**解决方法**:
1. 重新安装 WDK
2. 在 Visual Studio 中：工具 → 获取工具和功能 → 添加 Windows 驱动程序开发组件

#### 错误: "LNK1104: 无法打开文件 'ntoskrnl.lib'"
**原因**: 库路径配置错误

**解决方法**:
1. 项目属性 → 链接器 → 常规 → 附加库目录
2. 添加: `$(DDK_LIB_PATH)`

#### 警告: C4100 未引用的形参
**解决方法**: 在函数开头添加
```c
UNREFERENCED_PARAMETER(ParameterName);
```

### 运行时错误

#### 驱动加载失败
查看系统事件日志：
```cmd
eventvwr.msc
```
查看: Windows 日志 → 系统 → 筛选当前日志 → 事件源 = Service Control Manager

#### 调试输出不显示
1. 确认 DebugView 以管理员身份运行
2. 启用 "Capture Kernel" 选项
3. 检查过滤器设置

---

## 性能优化

### 编译器优化选项

#### Release 配置优化
项目属性 → C/C++ → 优化：
- 优化: `最大优化 (偏好速度) /O2`
- 内联函数扩展: `任何适用项 /Ob2`
- 启用内部函数: `是 /Oi`

### 代码大小优化
```
优化: 最小大小 /O1
```

### 调试优化
```
优化: 已禁用 /Od
调试信息格式: 程序数据库 /Zi
```

---

## 持续集成 (CI)

### GitHub Actions 示例

创建 `.github/workflows/build.yml`:
```yaml
name: Build Driver

on: [push, pull_request]

jobs:
  build:
    runs-on: windows-latest
    
    steps:
    - uses: actions/checkout@v2
    
    - name: Setup MSBuild
      uses: microsoft/setup-msbuild@v1
    
    - name: Setup WDK
      run: |
        choco install windows-driver-kit -y
    
    - name: Build Driver
      run: |
        msbuild ProcessNotify.vcxproj /p:Configuration=Release /p:Platform=x64
    
    - name: Upload Artifacts
      uses: actions/upload-artifact@v2
      with:
        name: ProcessNotify-Driver
        path: x64/Release/ProcessNotify.sys
```

---

## 版本管理

### 设置驱动版本
在 `ProcessNotify.inf` 中修改：
```ini
[Version]
DriverVer=01/16/2025,1.0.0.0
```

在代码中定义版本：
```c
#define DRIVER_VERSION_MAJOR    1
#define DRIVER_VERSION_MINOR    0
#define DRIVER_VERSION_BUILD    0
#define DRIVER_VERSION_REVISION 0
```

---

## 清理和维护

### 清理构建输出
```cmd
REM Visual Studio
msbuild ProcessNotify.vcxproj /t:Clean

REM 手动清理
del /s /q x64\* Win32\* *.log *.wrn *.err
```

### 重建所有配置
```cmd
msbuild ProcessNotify.vcxproj /t:Rebuild /p:Configuration=Debug /p:Platform=x64
msbuild ProcessNotify.vcxproj /t:Rebuild /p:Configuration=Release /p:Platform=x64
msbuild ProcessNotify.vcxproj /t:Rebuild /p:Configuration=Debug /p:Platform=Win32
msbuild ProcessNotify.vcxproj /t:Rebuild /p:Configuration=Release /p:Platform=Win32
```

---

## 自动化构建脚本

### build_all.bat
```batch
@echo off
echo Building ProcessNotify Driver - All Configurations
echo.

echo [1/4] Building Debug x64...
msbuild ProcessNotify.vcxproj /p:Configuration=Debug /p:Platform=x64 /v:minimal
if errorlevel 1 goto error

echo [2/4] Building Release x64...
msbuild ProcessNotify.vcxproj /p:Configuration=Release /p:Platform=x64 /v:minimal
if errorlevel 1 goto error

echo [3/4] Building Debug Win32...
msbuild ProcessNotify.vcxproj /p:Configuration=Debug /p:Platform=Win32 /v:minimal
if errorlevel 1 goto error

echo [4/4] Building Release Win32...
msbuild ProcessNotify.vcxproj /p:Configuration=Release /p:Platform=Win32 /v:minimal
if errorlevel 1 goto error

echo.
echo ========================================
echo All builds completed successfully!
echo ========================================
echo.
dir x64\Release\ProcessNotify.sys
dir x64\Debug\ProcessNotify.sys
dir Win32\Release\ProcessNotify.sys
dir Win32\Debug\ProcessNotify.sys
goto end

:error
echo.
echo ========================================
echo Build failed!
echo ========================================
exit /b 1

:end
pause
```

---

## 参考链接

- [WDK 文档](https://docs.microsoft.com/windows-hardware/drivers/)
- [驱动开发最佳实践](https://docs.microsoft.com/windows-hardware/drivers/gettingstarted/writing-your-first-driver)
- [签名驱动](https://docs.microsoft.com/windows-hardware/drivers/install/driver-signing)
- [OSR 驱动开发社区](https://www.osronline.com/)

---

**更新日期**: 2025-01-16
