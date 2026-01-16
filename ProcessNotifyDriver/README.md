# Process Notify Driver - 进程创建通知驱动

## 概述

这是一个Windows内核模式驱动程序，演示如何使用 `PsSetCreateProcessNotifyRoutine` 注册进程创建/退出回调，并在回调中使用 `ZwQueryInformationProcess` 获取子进程的完整文件路径。

## 功能特性

- ✅ 监控系统中所有进程的创建和退出事件
- ✅ 使用 `ZwQueryInformationProcess` + `ProcessImageFileName` 获取完整路径
- ✅ 正确的 PagedPool 内存管理
- ✅ 完善的错误处理和资源清理
- ✅ 详细的代码注释说明每个步骤
- ✅ 支持 Windows 7 及以上版本

## 技术要点

### 1. 进程创建回调

```c
VOID CreateProcessNotifyRoutine(
    HANDLE ParentId,    // 父进程ID
    HANDLE ProcessId,   // 子进程ID
    BOOLEAN Create      // TRUE=创建, FALSE=退出
);
```

- **IRQL级别**: `PASSIVE_LEVEL`（可以安全调用大多数系统API）
- **注册**: `PsSetCreateProcessNotifyRoutine(..., FALSE)`
- **注销**: `PsSetCreateProcessNotifyRoutine(..., TRUE)`

### 2. 获取进程路径的步骤

#### 步骤 1: 打开进程句柄
```c
ZwOpenProcess(
    &hProcess,
    PROCESS_QUERY_INFORMATION,
    &objAttr,
    &clientId
);
```

#### 步骤 2: 查询所需缓冲区大小
```c
ZwQueryInformationProcess(
    hProcess,
    ProcessImageFileName,
    NULL,                    // 缓冲区为NULL
    0,                       // 长度为0
    &returnLength            // 返回所需大小
);
```

#### 步骤 3: 分配 PagedPool 内存
```c
pImageFileName = (PUNICODE_STRING)ExAllocatePoolWithTag(
    PagedPool,
    bufferSize,
    'gImI'    // 内存标签，用于调试
);
```

**为什么使用 PagedPool？**
- 回调在 `PASSIVE_LEVEL` 执行
- PagedPool 更加经济，可以被换出到磁盘
- 如果在 `DISPATCH_LEVEL`，必须使用 `NonPagedPool`

#### 步骤 4: 获取实际路径
```c
ZwQueryInformationProcess(
    hProcess,
    ProcessImageFileName,
    pImageFileName,
    bufferSize,
    &returnLength
);
```

#### 步骤 5: 处理 UNICODE_STRING
```c
if (pImageFileName->Length > 0 && 
    pImageFileName->Buffer != NULL) {
    KdPrint(("Path: %wZ\n", pImageFileName));  // %wZ格式化UNICODE_STRING
}
```

#### 步骤 6: 清理资源
```c
ExFreePoolWithTag(pImageFileName, 'gImI');
ZwClose(hProcess);
```

### 3. 关键数据结构

#### UNICODE_STRING
```c
typedef struct _UNICODE_STRING {
    USHORT Length;          // 当前字符串长度（字节）
    USHORT MaximumLength;   // 缓冲区最大长度（字节）
    PWSTR  Buffer;          // 指向宽字符缓冲区的指针
} UNICODE_STRING, *PUNICODE_STRING;
```

#### ProcessImageFileName (InfoClass=27)
返回 `UNICODE_STRING` 结构，包含进程的完整 NT 路径，例如：
- `\Device\HarddiskVolume2\Windows\System32\notepad.exe`
- `\Device\HarddiskVolume2\Program Files\MyApp\app.exe`

## 构建方法

### 前提条件
- Windows Driver Kit (WDK) 7.1 或更高版本
- Visual Studio 2019/2022 (带有 Windows Driver 开发组件)
- 测试证书或代码签名证书

### 使用 WDK 构建环境

1. 打开 WDK 构建环境命令提示符
2. 导航到驱动源码目录：
   ```
   cd C:\path\to\ProcessNotifyDriver
   ```
3. 执行构建命令：
   ```
   build -cZ
   ```

### 使用 Visual Studio

1. 创建新的 "Kernel Mode Driver (WDM)" 项目
2. 添加 `ProcessNotify.c` 到项目
3. 配置项目属性：
   - **C/C++** → **General** → **Warning Level**: Level4 (/W4)
   - **Driver Settings** → **Target OS Version**: Windows 7
   - **Driver Settings** → **Target Platform**: Desktop
4. 构建解决方案 (F7)

### 输出文件
- `ProcessNotify.sys` - 驱动程序二进制文件
- `ProcessNotify.inf` - 安装配置文件
- `ProcessNotify.pdb` - 调试符号文件

## 安装和测试

### 测试签名模式 (开发环境)

1. **启用测试签名模式**（需要管理员权限）：
   ```cmd
   bcdedit /set testsigning on
   ```
   重启系统使更改生效。

2. **签名驱动程序**：
   ```cmd
   makecert -r -pe -ss PrivateCertStore -n "CN=ProcessNotifyDriver Test" TestCert.cer
   signtool sign /s PrivateCertStore /n "ProcessNotifyDriver Test" ProcessNotify.sys
   ```

3. **创建服务并启动**：
   ```cmd
   sc create ProcessNotify type= kernel binPath= C:\path\to\ProcessNotify.sys
   sc start ProcessNotify
   ```

4. **查看调试输出**：
   - 使用 DebugView (Sysinternals) 工具查看 `KdPrint` 输出
   - 或者通过内核调试器 (WinDbg) 连接查看

### 验证驱动是否工作

1. 启动驱动后，打开 DebugView
2. 启动任何应用程序（如 notepad.exe）
3. 在 DebugView 中应该看到类似输出：
   ```
   ProcessNotifyDriver: Process CREATED - PID=1234, ParentPID=5678
   ProcessNotifyDriver: [SUCCESS] Process Image Path:
     PID: 1234
     Parent PID: 5678
     Path Length: 94 bytes
     Path: \Device\HarddiskVolume2\Windows\System32\notepad.exe
   ```

### 停止和卸载驱动

```cmd
sc stop ProcessNotify
sc delete ProcessNotify
```

## 调试技巧

### 使用 WinDbg 内核调试

1. 配置目标机器启用内核调试：
   ```cmd
   bcdedit /debug on
   bcdedit /dbgsettings serial debugport:1 baudrate:115200
   ```

2. 在 WinDbg 中设置断点：
   ```
   bu ProcessNotify!CreateProcessNotifyRoutine
   ```

3. 使用符号文件 (.pdb) 进行源码级调试

### 内存泄漏检测

使用 Driver Verifier 检测内存泄漏：
```cmd
verifier /standard /driver ProcessNotify.sys
```

Driver Verifier 会跟踪所有带标签的内存分配，未释放的内存会在驱动卸载时报告。

### 常见问题排查

**Q: 驱动加载失败，错误代码 0xC0000428**  
A: 驱动未签名或签名无效。在测试模式下需要启用测试签名。

**Q: ZwQueryInformationProcess 返回 STATUS_ACCESS_DENIED**  
A: 进程句柄访问权限不足，确保使用 `PROCESS_QUERY_INFORMATION` 权限。

**Q: 获取到的路径为空或损坏**  
A: 检查 `returnLength` 是否合理，确保分配了足够的缓冲区。

**Q: 系统蓝屏 (BSOD)**  
A: 可能的原因：
- 在错误的 IRQL 级别调用函数
- 内存访问违规
- 未正确释放资源
- 使用 WinDbg 分析崩溃转储文件 (MEMORY.DMP)

## 扩展功能建议

基于此驱动，可以实现以下高级功能：

1. **进程白名单/黑名单**
   - 检查路径是否在允许列表中
   - 阻止特定路径的进程启动

2. **用户模式通信**
   - 创建设备对象和符号链接
   - 通过 IOCTL 与用户模式应用通信
   - 将进程事件传递给用户态服务

3. **进程树跟踪**
   - 维护进程父子关系树
   - 跟踪进程启动链

4. **路径规范化**
   - 将 NT 路径转换为 DOS 路径
   - 使用 `IoVolumeDeviceToDosName`

5. **性能优化**
   - 使用 Lookaside List 优化内存分配
   - 实现内存池缓存机制

6. **日志记录**
   - 将事件写入 ETW (Event Tracing for Windows)
   - 持久化日志到文件系统

## 安全注意事项

⚠️ **警告**：内核驱动在最高权限级别运行，任何错误都可能导致系统崩溃或安全漏洞。

- ✅ 始终验证所有输入参数
- ✅ 正确处理所有错误情况
- ✅ 确保资源清理的异常安全性
- ✅ 避免在回调中执行耗时操作
- ✅ 使用 try-except 保护可能失败的内存访问
- ✅ 在生产环境使用代码签名证书签名驱动

## 参考资源

### 官方文档
- [PsSetCreateProcessNotifyRoutine](https://docs.microsoft.com/en-us/windows-hardware/drivers/ddi/ntddk/nf-ntddk-pssetcreateprocessnotifyroutine)
- [ZwQueryInformationProcess](https://docs.microsoft.com/en-us/windows/win32/api/winternl/nf-winternl-ntqueryinformationprocess)
- [ExAllocatePoolWithTag](https://docs.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-exallocatepoolwithtag)

### 相关技术
- Windows Driver Framework (WDF)
- Process Monitor (ProcMon) 工作原理
- Anti-Virus/EDR 实现技术
- 进程行为监控

## 许可证

此代码仅供学习和研究使用。在生产环境使用前请确保充分测试。

## 版本历史

- **v1.0.0** (2025-01-16)
  - 初始版本
  - 实现基本进程创建/退出监控
  - 使用 ZwQueryInformationProcess 获取路径
  - 完整的错误处理和资源管理

## 作者

Process Notify Driver - Windows Kernel Development Example

---

**注意**: 此驱动程序仅用于教育和研究目的。在生产环境部署内核驱动前，请确保经过充分的测试和安全审查。
