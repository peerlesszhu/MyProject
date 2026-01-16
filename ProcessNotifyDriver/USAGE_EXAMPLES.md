# ProcessNotify Driver - 使用示例和代码说明

## 目录
1. [快速开始](#快速开始)
2. [核心概念详解](#核心概念详解)
3. [代码示例](#代码示例)
4. [常见应用场景](#常见应用场景)
5. [故障排除](#故障排除)

---

## 快速开始

### 最简单的测试方法

1. **编译驱动**（使用 WDK 或 Visual Studio）
2. **以管理员身份运行安装脚本**：
   ```cmd
   install_driver.bat
   ```
3. **下载并运行 DebugView**：
   - 下载地址: https://live.sysinternals.com/DebugView.exe
   - 菜单: Capture → Capture Kernel
   - 菜单: Edit → Filter/Highlight → 添加过滤器 "ProcessNotify*"
4. **测试驱动**：
   - 打开记事本: `notepad.exe`
   - 在 DebugView 中应该看到输出

### 预期输出示例

```
ProcessNotifyDriver: Process CREATED - PID=5432, ParentPID=1234
ProcessNotifyDriver: [SUCCESS] Process Image Path:
  PID: 5432
  Parent PID: 1234
  Path Length: 94 bytes
  Path: \Device\HarddiskVolume2\Windows\System32\notepad.exe
```

---

## 核心概念详解

### 1. 进程创建回调机制

Windows 内核提供了三种进程通知回调：

| API | 回调时机 | 提供信息 | IRQL |
|-----|---------|---------|------|
| `PsSetCreateProcessNotifyRoutine` | 进程创建/退出后 | 基本信息 | PASSIVE_LEVEL |
| `PsSetCreateProcessNotifyRoutineEx` | 进程创建/退出后 | 扩展信息 | PASSIVE_LEVEL |
| `PsSetCreateProcessNotifyRoutineEx2` | 进程创建/退出后 | 完整信息 | PASSIVE_LEVEL |

**本驱动使用的是第一种**，因为：
- ✅ 兼容性最好（Windows 2000+）
- ✅ 简单易用
- ✅ 满足大多数需求

### 2. ZwQueryInformationProcess 详解

#### 函数签名
```c
NTSTATUS ZwQueryInformationProcess(
    HANDLE ProcessHandle,              // 进程句柄
    PROCESSINFOCLASS ProcessInformationClass,  // 信息类别
    PVOID ProcessInformation,          // 输出缓冲区
    ULONG ProcessInformationLength,    // 缓冲区大小
    PULONG ReturnLength                // 实际/所需大小
);
```

#### 常用的 ProcessInformationClass 值

| 值 | 名称 | 返回内容 | 用途 |
|----|------|---------|------|
| 0 | `ProcessBasicInformation` | PEB地址、父进程ID等 | 获取基本进程信息 |
| 27 | `ProcessImageFileName` | 完整NT路径 | **本驱动使用** |
| 43 | `ProcessImageFileNameWin32` | DOS路径 (Win10+) | 获取 C:\\ 格式路径 |

#### NT路径 vs DOS路径

```
NT路径:   \Device\HarddiskVolume2\Windows\System32\notepad.exe
DOS路径:  C:\Windows\System32\notepad.exe
```

**转换方法**：
```c
// NT → DOS 转换需要查询卷设备映射
// 简化方法：字符串替换（不推荐，仅演示）
// 完整方法：使用 IoVolumeDeviceToDosName
```

### 3. 内存池管理

#### PagedPool vs NonPagedPool

| 类型 | 特点 | 使用场景 | IRQL要求 |
|------|------|---------|---------|
| **PagedPool** | 可换出到磁盘 | 大缓冲区、非紧急数据 | ≤ APC_LEVEL |
| **NonPagedPool** | 始终驻留内存 | 中断处理、DMA | 任何级别 |

**本驱动使用 PagedPool 的原因**：
- 回调在 PASSIVE_LEVEL 执行 ✅
- 路径信息不是紧急数据 ✅
- 节省宝贵的非分页内存 ✅

#### 内存标签（Pool Tag）

```c
ExAllocatePoolWithTag(PagedPool, size, 'gImI');
//                                       ^^^^
//                                       标签（反向字节序）
```

**标签的作用**：
- 内存泄漏调试：`!poolused` 命令
- 识别内存所有者
- 追踪未释放的内存

---

## 代码示例

### 示例 1: 最小实现（核心逻辑）

```c
VOID ProcessCallback(HANDLE ParentId, HANDLE ProcessId, BOOLEAN Create)
{
    if (!Create) return;  // 只处理创建事件
    
    HANDLE hProcess;
    CLIENT_ID cid = {ProcessId, NULL};
    OBJECT_ATTRIBUTES oa;
    
    InitializeObjectAttributes(&oa, NULL, OBJ_KERNEL_HANDLE, NULL, NULL);
    
    // 打开进程
    if (!NT_SUCCESS(ZwOpenProcess(&hProcess, PROCESS_QUERY_INFORMATION, &oa, &cid)))
        return;
    
    // 查询大小
    ULONG size;
    ZwQueryInformationProcess(hProcess, ProcessImageFileName, NULL, 0, &size);
    
    // 分配内存
    PUNICODE_STRING path = ExAllocatePoolWithTag(PagedPool, size, 'PMON');
    if (path) {
        // 获取路径
        if (NT_SUCCESS(ZwQueryInformationProcess(hProcess, ProcessImageFileName, 
                                                   path, size, &size))) {
            KdPrint(("进程创建: %wZ\n", path));
        }
        ExFreePoolWithTag(path, 'PMON');
    }
    
    ZwClose(hProcess);
}
```

### 示例 2: 添加路径过滤

```c
BOOLEAN IsTargetProcess(PUNICODE_STRING Path)
{
    UNICODE_STRING target;
    RtlInitUnicodeString(&target, L"\\notepad.exe");
    
    // 检查路径是否以目标字符串结尾
    if (Path->Length >= target.Length) {
        PWCHAR end = (PWCHAR)((PUCHAR)Path->Buffer + Path->Length - target.Length);
        return (RtlCompareMemory(end, target.Buffer, target.Length) == target.Length);
    }
    return FALSE;
}

// 在回调中使用
if (NT_SUCCESS(...)) {
    if (IsTargetProcess(pImageFileName)) {
        KdPrint(("检测到目标进程启动！\n"));
        // 执行特定操作...
    }
}
```

### 示例 3: 进程树追踪

```c
typedef struct _PROCESS_NODE {
    HANDLE ProcessId;
    HANDLE ParentId;
    UNICODE_STRING ImagePath;
    LIST_ENTRY ListEntry;
} PROCESS_NODE, *PPROCESS_NODE;

LIST_ENTRY g_ProcessList;
KSPIN_LOCK g_ProcessListLock;

VOID InitProcessTracking()
{
    InitializeListHead(&g_ProcessList);
    KeInitializeSpinLock(&g_ProcessListLock);
}

VOID TrackProcess(HANDLE ProcessId, HANDLE ParentId, PUNICODE_STRING Path)
{
    PPROCESS_NODE node = ExAllocatePoolWithTag(NonPagedPool, 
                                                sizeof(PROCESS_NODE), 'NDON');
    if (node) {
        node->ProcessId = ProcessId;
        node->ParentId = ParentId;
        
        // 复制路径
        node->ImagePath.Buffer = ExAllocatePoolWithTag(NonPagedPool, 
                                                        Path->Length, 'HTAP');
        if (node->ImagePath.Buffer) {
            node->ImagePath.Length = Path->Length;
            node->ImagePath.MaximumLength = Path->Length;
            RtlCopyMemory(node->ImagePath.Buffer, Path->Buffer, Path->Length);
        }
        
        KIRQL oldIrql;
        KeAcquireSpinLock(&g_ProcessListLock, &oldIrql);
        InsertTailList(&g_ProcessList, &node->ListEntry);
        KeReleaseSpinLock(&g_ProcessListLock, oldIrql);
    }
}
```

### 示例 4: 与用户模式通信

```c
// 驱动侧：创建设备
NTSTATUS CreateControlDevice(PDRIVER_OBJECT DriverObject)
{
    UNICODE_STRING devName, symLink;
    PDEVICE_OBJECT DeviceObject;
    
    RtlInitUnicodeString(&devName, L"\\Device\\ProcessNotify");
    RtlInitUnicodeString(&symLink, L"\\??\\ProcessNotify");
    
    NTSTATUS status = IoCreateDevice(
        DriverObject,
        0,
        &devName,
        FILE_DEVICE_UNKNOWN,
        0,
        FALSE,
        &DeviceObject
    );
    
    if (NT_SUCCESS(status)) {
        IoCreateSymbolicLink(&symLink, &devName);
    }
    
    return status;
}

// 用户模式：连接设备
HANDLE hDevice = CreateFile(
    L"\\\\.\\ProcessNotify",
    GENERIC_READ | GENERIC_WRITE,
    0,
    NULL,
    OPEN_EXISTING,
    0,
    NULL
);
```

---

## 常见应用场景

### 1. 安全软件 / EDR

```c
// 检测可疑进程启动
BOOLEAN IsSuspiciousProcess(PUNICODE_STRING Path)
{
    // 检查是否从临时目录启动
    if (wcsstr(Path->Buffer, L"\\Temp\\")) return TRUE;
    
    // 检查是否有双扩展名
    if (wcsstr(Path->Buffer, L".pdf.exe")) return TRUE;
    
    // 检查是否在系统目录但名称可疑
    if (wcsstr(Path->Buffer, L"\\System32\\") && 
        wcsstr(Path->Buffer, L"svch0st.exe"))  // 拼写错误的 svchost
        return TRUE;
    
    return FALSE;
}
```

### 2. 应用程序白名单

```c
PCWSTR g_AllowedProcesses[] = {
    L"\\Windows\\System32\\",
    L"\\Windows\\explorer.exe",
    L"\\Program Files\\MyApp\\",
    NULL
};

BOOLEAN IsAllowedProcess(PUNICODE_STRING Path)
{
    for (int i = 0; g_AllowedProcesses[i]; i++) {
        if (wcsstr(Path->Buffer, g_AllowedProcesses[i]))
            return TRUE;
    }
    return FALSE;
}

// 在回调中
if (!IsAllowedProcess(path)) {
    KdPrint(("警告：未授权进程启动: %wZ\n", path));
    // 记录事件、发送告警等
}
```

### 3. 进程启动性能监控

```c
typedef struct _PROCESS_STATS {
    LARGE_INTEGER TotalCreations;
    LARGE_INTEGER TotalExits;
    LARGE_INTEGER AverageLifetime;
} PROCESS_STATS;

PROCESS_STATS g_Stats = {0};

VOID UpdateStats(BOOLEAN Create, LARGE_INTEGER Timestamp)
{
    if (Create) {
        InterlockedIncrement64(&g_Stats.TotalCreations.QuadPart);
    } else {
        InterlockedIncrement64(&g_Stats.TotalExits.QuadPart);
    }
}
```

### 4. DLL注入检测

```c
// 监控特定进程的创建，检查其是否被注入
VOID CheckForInjection(HANDLE ProcessId)
{
    // 实现思路：
    // 1. 在进程创建时记录其PID
    // 2. 延迟几秒后检查其加载的模块
    // 3. 对比是否有非预期的DLL
    
    // 需要配合 PsSetLoadImageNotifyRoutine 使用
}
```

---

## 故障排除

### 问题 1: 驱动加载失败

**症状**：`sc start ProcessNotify` 返回错误

**可能原因和解决方法**：

1. **错误 577 (ERROR_INVALID_IMAGE_HASH)**
   ```
   原因：驱动未签名
   解决：bcdedit /set testsigning on && 重启
   ```

2. **错误 1275 (ERROR_DRIVER_BLOCKED)**
   ```
   原因：驱动被策略阻止
   解决：检查 Windows Defender 或组策略设置
   ```

3. **错误 1114 (ERROR_INIT_FAILURE)**
   ```
   原因：DriverEntry 返回失败状态
   解决：检查驱动日志，调试 DriverEntry
   ```

### 问题 2: 看不到调试输出

**检查清单**：
- [ ] DebugView 是否以管理员身份运行？
- [ ] "Capture Kernel" 选项是否已启用？
- [ ] 是否添加了过滤器（可能过滤掉了输出）？
- [ ] 驱动是否实际加载成功？（`sc query ProcessNotify`）

**增强调试输出**：
```c
// 在 DriverEntry 中添加
DbgPrintEx(DPFLTR_IHVDRIVER_ID, DPFLTR_ERROR_LEVEL, 
           "ProcessNotify: DriverEntry called\n");
```

### 问题 3: 蓝屏 (BSOD)

**常见原因**：

1. **IRQL_NOT_LESS_OR_EQUAL**
   - 原因：在高 IRQL 级别访问分页内存
   - 解决：使用 NonPagedPool 或降低 IRQL

2. **SYSTEM_SERVICE_EXCEPTION**
   - 原因：传递给系统函数的参数无效
   - 解决：检查所有指针和缓冲区大小

3. **DRIVER_VERIFIER_DETECTED_VIOLATION**
   - 原因：Driver Verifier 检测到错误
   - 解决：修复报告的具体问题

**分析崩溃**：
```cmd
# 使用 WinDbg 打开内存转储
windbg -z C:\Windows\MEMORY.DMP

# 常用命令
!analyze -v          # 自动分析
kv                   # 查看调用栈
!thread              # 查看当前线程
!pool <address>      # 检查内存池
```

### 问题 4: 内存泄漏

**检测方法**：

1. **启用 Driver Verifier**
   ```cmd
   verifier /standard /driver ProcessNotify.sys
   ```

2. **手动检查**
   ```cmd
   # 在 WinDbg 中
   !poolused 4 IImg    # 查看标签为 'IImg' 的内存分配
   ```

**修复方法**：
- 确保每个 `ExAllocatePoolWithTag` 都有对应的 `ExFreePoolWithTag`
- 使用相同的标签进行分配和释放
- 在所有错误路径中释放资源

---

## 性能优化建议

### 1. 使用 Lookaside List

```c
PAGED_LOOKASIDE_LIST g_PathBufferLookasideList;

// 在 DriverEntry 中初始化
ExInitializePagedLookasideList(
    &g_PathBufferLookasideList,
    NULL, NULL,
    0,
    4096,
    'LHAP',
    0
);

// 在回调中使用
PVOID buffer = ExAllocateFromPagedLookasideList(&g_PathBufferLookasideList);
// ... 使用 ...
ExFreeToPagedLookasideList(&g_PathBufferLookasideList, buffer);

// 在 DriverUnload 中清理
ExDeletePagedLookasideList(&g_PathBufferLookasideList);
```

### 2. 减少内核打印

```c
// 生产环境禁用详细日志
#ifdef DEBUG_BUILD
    #define TRACE(fmt, ...) KdPrint((fmt, ##__VA_ARGS__))
#else
    #define TRACE(fmt, ...) ((void)0)
#endif
```

### 3. 异步处理

```c
// 将耗时操作放到工作线程
typedef struct _WORK_ITEM_CONTEXT {
    HANDLE ProcessId;
    UNICODE_STRING ImagePath;
} WORK_ITEM_CONTEXT;

VOID WorkerRoutine(PVOID Context)
{
    PWORK_ITEM_CONTEXT ctx = (PWORK_ITEM_CONTEXT)Context;
    
    // 执行耗时操作...
    
    // 清理
    if (ctx->ImagePath.Buffer)
        ExFreePool(ctx->ImagePath.Buffer);
    ExFreePool(ctx);
}

// 在回调中
PWORK_ITEM_CONTEXT ctx = ExAllocatePoolWithTag(NonPagedPool, sizeof(*ctx), 'KROW');
if (ctx) {
    ctx->ProcessId = ProcessId;
    // 复制路径...
    
    PIO_WORKITEM workItem = IoAllocateWorkItem(DeviceObject);
    IoQueueWorkItem(workItem, WorkerRoutine, DelayedWorkQueue, ctx);
}
```

---

## 参考资源

### 推荐工具
- **DebugView**: 查看内核日志
- **WinDbg**: 内核调试
- **OSR Driver Loader**: 加载测试驱动
- **Process Monitor**: 分析进程行为

### 学习资源
- Windows Internals (书籍)
- OSR Online: https://www.osronline.com
- MSDN Driver Development: https://docs.microsoft.com/windows-hardware/drivers

---

**最后更新**: 2025-01-16
