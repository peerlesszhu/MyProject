# Windows 内核驱动项目 - 进程创建监控

## 项目位置

本项目包含一个完整的 Windows 内核驱动程序示例，用于监控进程创建并获取进程完整路径。

📁 **驱动项目目录**: [`ProcessNotifyDriver/`](ProcessNotifyDriver/)

---

## 快速开始

### 1. 进入项目目录
```bash
cd ProcessNotifyDriver
```

### 2. 阅读快速开始指南
打开 [`ProcessNotifyDriver/QUICKSTART.md`](ProcessNotifyDriver/QUICKSTART.md) 了解如何在 5 分钟内运行驱动。

### 3. 查看完整文档
打开 [`ProcessNotifyDriver/INDEX.md`](ProcessNotifyDriver/INDEX.md) 查看所有文档导航。

---

## 项目内容

### 核心驱动代码
- ✅ **PsSetCreateProcessNotifyRoutine** - 进程创建回调注册
- ✅ **ZwQueryInformationProcess** - 获取进程完整路径（ProcessImageFileName）
- ✅ **PagedPool 内存管理** - 正确的内核内存分配和释放
- ✅ **完整错误处理** - 生产级别的错误处理机制
- ✅ **详细中文注释** - 每个步骤都有说明

### 完整文档
- 📖 **5分钟快速开始** ([QUICKSTART.md](ProcessNotifyDriver/QUICKSTART.md))
- 📖 **技术原理详解** ([README.md](ProcessNotifyDriver/README.md))
- 📖 **代码示例集合** ([USAGE_EXAMPLES.md](ProcessNotifyDriver/USAGE_EXAMPLES.md))
- 📖 **构建部署指南** ([BUILD_INSTRUCTIONS.md](ProcessNotifyDriver/BUILD_INSTRUCTIONS.md))
- 📖 **项目架构总览** ([PROJECT_OVERVIEW.md](ProcessNotifyDriver/PROJECT_OVERVIEW.md))
- 📖 **文档导航索引** ([INDEX.md](ProcessNotifyDriver/INDEX.md))

### 自动化工具
- 🚀 **install_driver.bat** - 一键安装驱动（自动处理测试签名）
- 🗑️ **uninstall_driver.bat** - 一键卸载驱动

---

## 技术亮点

### 实现的核心功能

```c
// 1. 注册进程创建回调
PsSetCreateProcessNotifyRoutine(CreateProcessNotifyRoutine, FALSE);

// 2. 在回调中打开进程
ZwOpenProcess(&hProcess, PROCESS_QUERY_INFORMATION, &objAttr, &clientId);

// 3. 查询所需缓冲区大小
ZwQueryInformationProcess(hProcess, ProcessImageFileName, NULL, 0, &returnLength);

// 4. 从 PagedPool 分配内存
pImageFileName = ExAllocatePoolWithTag(PagedPool, bufferSize, 'gImI');

// 5. 获取完整进程路径
ZwQueryInformationProcess(hProcess, ProcessImageFileName, pImageFileName, bufferSize, &returnLength);

// 6. 输出路径信息
KdPrint(("Path: %wZ\n", pImageFileName));

// 7. 释放资源
ExFreePoolWithTag(pImageFileName, 'gImI');
ZwClose(hProcess);
```

### 输出示例

当系统中创建新进程时（例如启动记事本），驱动会输出：

```
ProcessNotifyDriver: Process CREATED - PID=1234, ParentPID=5678
ProcessNotifyDriver: [SUCCESS] Process Image Path:
  PID: 1234
  Parent PID: 5678
  Path Length: 94 bytes
  Path: \Device\HarddiskVolume2\Windows\System32\notepad.exe
```

---

## 适用场景

### 🛡️ 安全软件
- 防病毒 / 反恶意软件
- EDR (终端检测与响应)
- HIPS (主机入侵防御系统)

### 📊 系统监控
- 进程行为分析
- 性能监控工具
- 系统审计工具

### 🔒 访问控制
- 应用程序白名单
- 进程启动策略
- 企业安全管理

### 🔍 取证分析
- 进程创建链追踪
- 攻击路径分析
- 事件记录和审计

---

## 开发环境要求

### 必需软件
- ✅ Windows 10/11 (64位)
- ✅ Visual Studio 2019 或 2022
- ✅ Windows Driver Kit (WDK) 10+
- ✅ 管理员权限

### 可选工具
- 🔍 DebugView - 查看内核日志
- 🐛 WinDbg - 内核调试
- 🔧 OSR Driver Loader - 驱动加载工具

---

## 项目文件概览

```
ProcessNotifyDriver/
│
├── 📄 源代码文件 (3个)
│   ├── ProcessNotify.c           # 完整实现（~400行，详细注释）
│   ├── ProcessNotify_Simple.c    # 简化版本（~100行，适合学习）
│   └── ProcessNotify.h           # 头文件
│
├── 🔧 构建文件 (4个)
│   ├── ProcessNotify.vcxproj     # Visual Studio 项目
│   ├── sources                   # WDK 构建配置
│   ├── makefile                  # WDK makefile
│   └── ProcessNotify.inf         # 驱动安装配置
│
├── 🚀 自动化脚本 (2个)
│   ├── install_driver.bat        # 安装脚本
│   └── uninstall_driver.bat      # 卸载脚本
│
└── 📚 文档文件 (6个)
    ├── INDEX.md                  # 文档导航（推荐起点）
    ├── QUICKSTART.md             # 5分钟快速开始
    ├── README.md                 # 技术原理详解
    ├── USAGE_EXAMPLES.md         # 代码示例和应用
    ├── BUILD_INSTRUCTIONS.md     # 构建和部署指南
    └── PROJECT_OVERVIEW.md       # 项目架构总览
```

---

## 开始使用

### 方法 1: 快速测试（推荐新手）

```cmd
# 1. 进入驱动目录
cd ProcessNotifyDriver

# 2. 打开快速开始指南
start QUICKSTART.md
```

### 方法 2: 深入学习（推荐开发者）

```cmd
# 1. 进入驱动目录
cd ProcessNotifyDriver

# 2. 打开文档导航
start INDEX.md

# 3. 根据导航选择适合的文档阅读
```

### 方法 3: 直接动手（推荐有经验者）

```cmd
# 1. 用 Visual Studio 打开项目
start ProcessNotify.vcxproj

# 2. 按 F7 编译

# 3. 以管理员身份运行安装脚本
install_driver.bat

# 4. 使用 DebugView 查看输出
```

---

## 学习路径建议

### 🎯 路径 1: 快速体验（1小时）
```
QUICKSTART.md → 编译安装 → 查看输出 → 阅读 Simple 版本代码
```
**适合**: 想快速了解驱动开发的初学者

### 🎯 路径 2: 系统学习（4小时）
```
INDEX.md → README.md → ProcessNotify.c → USAGE_EXAMPLES.md → 实践项目
```
**适合**: 想深入学习内核驱动的开发者

### 🎯 路径 3: 精通掌握（2-4周）
```
所有文档 → 完整代码分析 → 实现高级功能 → 性能优化 → 项目开发
```
**适合**: 目标成为驱动开发专家的学习者

---

## ⚠️ 重要提示

### 安全警告
内核驱动在最高权限运行（Ring 0），任何错误都可能导致：
- 💥 系统崩溃（蓝屏）
- 🔒 安全漏洞
- 💾 数据损坏

**强烈建议**：
1. ✅ 在虚拟机中测试
2. ✅ 使用 Driver Verifier 检测问题
3. ✅ 充分测试后再部署到生产环境
4. ✅ 使用正式代码签名证书

### 测试签名模式
开发和测试时需要启用测试签名模式：
```cmd
bcdedit /set testsigning on
```
这会在桌面右下角显示"测试模式"水印。

---

## 技术支持

### 遇到问题？

1. **首先查看文档**
   - [QUICKSTART.md](ProcessNotifyDriver/QUICKSTART.md) 的常见问题部分
   - [USAGE_EXAMPLES.md](ProcessNotifyDriver/USAGE_EXAMPLES.md) 的故障排除章节

2. **检查系统日志**
   ```cmd
   eventvwr.msc
   # 导航到: Windows日志 → 系统
   ```

3. **使用调试工具**
   - DebugView: 查看 KdPrint 输出
   - WinDbg: 高级内核调试

4. **查看官方文档**
   - [Windows Driver Documentation](https://docs.microsoft.com/windows-hardware/drivers/)
   - [OSR Online Community](https://www.osronline.com/)

---

## 版本信息

- **当前版本**: v1.0.0
- **创建日期**: 2025-01-16
- **最后更新**: 2025-01-16
- **兼容系统**: Windows 7 / 8 / 8.1 / 10 / 11 (32/64位)

---

## 许可证

本项目仅供**教育和研究**使用。

在生产环境使用前：
- 进行充分测试
- 获得必要的代码签名
- 遵守相关法律法规
- 考虑安全和隐私影响

---

## 立即开始！

准备好开始 Windows 内核驱动开发之旅了吗？

👉 **进入项目目录**: [`cd ProcessNotifyDriver`](ProcessNotifyDriver/)

👉 **打开快速指南**: [`QUICKSTART.md`](ProcessNotifyDriver/QUICKSTART.md)

👉 **查看所有文档**: [`INDEX.md`](ProcessNotifyDriver/INDEX.md)

---

**Happy Kernel Hacking! 🚀**

> "内核驱动开发是软件开发的终极挑战，也是最有成就感的领域之一。"

---

*本项目提供完整的中文文档和详细注释，适合中文开发者学习 Windows 内核驱动开发。*
