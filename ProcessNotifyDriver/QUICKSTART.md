# 🚀 快速开始指南 - ProcessNotify Driver

## 5分钟快速上手

### 步骤 1: 准备环境

确保你有：
- ✅ Windows 10/11 系统
- ✅ 管理员权限
- ✅ Visual Studio 2019/2022 + WDK

### 步骤 2: 编译驱动

#### 方法 A: 使用 Visual Studio
```
1. 打开 ProcessNotify.vcxproj
2. 选择配置：Release + x64
3. 按 F7 编译
4. 驱动文件：x64\Release\ProcessNotify.sys
```

#### 方法 B: 使用命令行
```cmd
# 打开 Developer Command Prompt for VS 2022
cd ProcessNotifyDriver
msbuild ProcessNotify.vcxproj /p:Configuration=Release /p:Platform=x64
```

### 步骤 3: 启用测试签名

```cmd
# 以管理员身份运行 CMD
bcdedit /set testsigning on
# 重启系统
shutdown /r /t 0
```

重启后，桌面右下角会显示"测试模式"水印。

### 步骤 4: 安装驱动

```cmd
# 以管理员身份在驱动目录运行
install_driver.bat
```

如果看到 `[成功] 驱动已启动`，说明安装成功！

### 步骤 5: 查看输出

1. **下载 DebugView**
   - 地址: https://live.sysinternals.com/DebugView.exe
   - 不需要安装，直接运行

2. **配置 DebugView**
   - 以管理员身份运行
   - 菜单: `Capture` → 勾选 `Capture Kernel`
   - 菜单: `Edit` → `Filter/Highlight`
   - 添加过滤器: `ProcessNotify*`

3. **测试驱动**
   ```cmd
   notepad.exe
   ```

4. **查看输出**
   在 DebugView 中应该看到：
   ```
   ProcessNotifyDriver: Process CREATED - PID=1234, ParentPID=5678
   ProcessNotifyDriver: [SUCCESS] Process Image Path:
     PID: 1234
     Parent PID: 5678
     Path Length: 94 bytes
     Path: \Device\HarddiskVolume2\Windows\System32\notepad.exe
   ```

### 步骤 6: 卸载驱动

```cmd
# 以管理员身份运行
uninstall_driver.bat
```

---

## 🎓 学习路径

### 1️⃣ 初学者（先看简化版）

**文件**: `ProcessNotify_Simple.c` (~100行)

**学习内容**:
- 驱动基本结构
- 进程回调注册
- 基本内存管理

**阅读顺序**:
```
ProcessNotify_Simple.c  →  编译测试  →  理解输出
```

### 2️⃣ 进阶者（看完整版）

**文件**: `ProcessNotify.c` (~400行)

**学习内容**:
- 完整错误处理
- 详细注释说明
- 最佳实践

**阅读顺序**:
```
ProcessNotify.c  →  对比简化版  →  理解区别  →  修改尝试
```

### 3️⃣ 深入研究（看文档）

**推荐阅读顺序**:
1. `README.md` - 技术概述
2. `USAGE_EXAMPLES.md` - 代码示例
3. `BUILD_INSTRUCTIONS.md` - 构建详解
4. `PROJECT_OVERVIEW.md` - 架构设计

---

## ⚠️ 常见问题

### Q1: 驱动加载失败 - 错误 577

**问题**: `sc start ProcessNotify` 返回错误 577

**原因**: 未启用测试签名模式

**解决**:
```cmd
bcdedit /set testsigning on
shutdown /r /t 0  # 重启
```

### Q2: 看不到调试输出

**检查清单**:
- [ ] DebugView 以管理员身份运行？
- [ ] 启用了 "Capture Kernel" 选项？
- [ ] 驱动确实已加载？（运行 `sc query ProcessNotify`）
- [ ] 过滤器设置正确？

**解决**:
```cmd
# 确认驱动状态
sc query ProcessNotify

# 应该显示：
# STATE: 4 RUNNING
```

### Q3: 编译失败 - 找不到 ntddk.h

**问题**: 编译时报错找不到内核头文件

**原因**: WDK 未正确安装

**解决**:
1. 重新安装 WDK
2. Visual Studio → 工具 → 获取工具和功能
3. 勾选 "Windows 驱动程序开发"

### Q4: 系统蓝屏 (BSOD)

**不要慌！**

1. 重启进入安全模式
2. 删除驱动服务：
   ```cmd
   sc delete ProcessNotify
   ```
3. 检查代码是否有修改
4. 使用 WinDbg 分析 `C:\Windows\MEMORY.DMP`

---

## 📚 代码示例

### 示例 1: 只监控特定程序

修改 `ProcessNotify.c` 中的回调函数：

```c
// 在获取路径后添加
if (pImageFileName->Length > 0 && pImageFileName->Buffer != NULL) {
    
    // 只关注 notepad.exe
    if (wcsstr(pImageFileName->Buffer, L"\\notepad.exe")) {
        KdPrint(("检测到记事本启动！PID=%lu\n", HandleToULong(ProcessId)));
        // 你的自定义处理...
    }
}
```

### 示例 2: 统计进程创建次数

```c
// 在文件开头添加全局变量
LONG g_ProcessCount = 0;

// 在回调函数的进程创建部分添加
InterlockedIncrement(&g_ProcessCount);
KdPrint(("进程总数: %ld\n", g_ProcessCount));
```

### 示例 3: 记录父子进程关系

```c
if (pImageFileName->Length > 0 && pImageFileName->Buffer != NULL) {
    KdPrint(("父进程: %lu → 子进程: %lu (%wZ)\n", 
             HandleToULong(ParentId),
             HandleToULong(ProcessId),
             pImageFileName));
}
```

---

## 🔧 调试技巧

### 使用 WinDbg 调试

1. **配置内核调试**（虚拟机）
   ```cmd
   bcdedit /debug on
   bcdedit /dbgsettings serial debugport:1 baudrate:115200
   ```

2. **在 WinDbg 中连接**
   - File → Kernel Debug
   - COM → 选择管道或串口
   - 等待连接

3. **设置断点**
   ```
   bu ProcessNotify!CreateProcessNotifyRoutine
   g
   ```

4. **查看变量**
   ```
   dt nt!_UNICODE_STRING <address>
   du <buffer_address>  # 显示Unicode字符串
   ```

### 查看驱动加载情况

```cmd
# 查看服务状态
sc query ProcessNotify

# 查看驱动模块
# 在 WinDbg 中
lm m ProcessNotify
```

---

## 📝 下一步

### 初学者
1. ✅ 成功加载和测试驱动
2. 📖 阅读 `ProcessNotify_Simple.c` 理解基本流程
3. 🔧 尝试修改输出内容
4. 📖 学习 `USAGE_EXAMPLES.md` 中的示例

### 进阶开发者
1. ✅ 理解完整版代码
2. 🔧 实现进程过滤功能
3. 🔧 添加用户模式通信
4. 📖 研究其他驱动开发技术

---

## 🎯 学习目标检查

完成本教程后，你应该能够：

- [ ] 理解 Windows 内核驱动的基本结构
- [ ] 注册和注销进程创建回调
- [ ] 使用 ZwQueryInformationProcess 查询进程信息
- [ ] 正确管理内核内存（PagedPool）
- [ ] 处理 UNICODE_STRING 结构
- [ ] 编译、签名和部署内核驱动
- [ ] 使用 DebugView 查看内核日志
- [ ] 理解基本的错误处理模式

---

## 💬 需要帮助？

### 调试输出不工作？
```cmd
# 检查驱动是否真的在运行
sc query ProcessNotify

# 手动启动驱动
sc start ProcessNotify

# 查看系统日志
eventvwr.msc
# 导航到: Windows日志 → 系统
```

### 驱动签名问题？
```cmd
# 确认测试签名已启用
bcdedit /enum {current} | findstr /i testsigning

# 应该显示: testsigning Yes
```

### 找不到 DebugView 输出？
- 确保以管理员身份运行
- 勾选 Capture → Capture Kernel
- 清除过滤器（Edit → Clear All）
- 重新启动驱动

---

## 📖 推荐资源

### 在线文档
- [Windows Driver Documentation](https://docs.microsoft.com/windows-hardware/drivers/)
- [OSR Online](https://www.osronline.com/) - 驱动开发社区
- [Vergilius Project](https://www.vergiliusproject.com/) - Windows 内核结构

### 书籍
- "Windows Internals" - Mark Russinovich
- "Windows Kernel Programming" - Pavel Yosifovich
- "Rootkits: Subverting the Windows Kernel" - Greg Hoglund

### 工具
- [DebugView](https://live.sysinternals.com/DebugView.exe)
- [WinDbg Preview](https://www.microsoft.com/store/productId/9PGJGD53TN86)
- [OSR Driver Loader](https://www.osronline.com/article.cfm%5earticle=157.htm)

---

## ✅ 快速检查清单

安装前：
- [ ] 安装了 Visual Studio + WDK
- [ ] 以管理员身份运行命令提示符
- [ ] 启用了测试签名模式
- [ ] 已重启系统

测试时：
- [ ] 编译成功生成 .sys 文件
- [ ] 运行 install_driver.bat 成功
- [ ] DebugView 已启动并配置
- [ ] 启动测试程序（如notepad）

看到输出：
- [ ] 在 DebugView 中看到进程创建日志
- [ ] 日志包含进程PID和路径
- [ ] 路径格式正确（\Device\...）

---

**祝你学习愉快！Happy Kernel Hacking! 🎉**

有问题？回到顶部查看常见问题，或阅读详细文档。
