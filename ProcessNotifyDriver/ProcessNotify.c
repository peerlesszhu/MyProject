/*******************************************************************************
 * ProcessNotify.c
 * 
 * Windows内核驱动 - 进程创建通知回调实现
 * 使用ZwQueryInformationProcess获取子进程完整路径
 * 
 * 功能：
 * 1. 注册进程创建/退出通知回调
 * 2. 在回调中使用ZwQueryInformationProcess获取进程映像路径
 * 3. 正确处理PagedPool内存分配和释放
 * 4. 完善的错误处理机制
 ******************************************************************************/

#include <ntddk.h>
#include <ntifs.h>
#include <ntstatus.h>

//
// 函数声明
//
DRIVER_UNLOAD DriverUnload;
DRIVER_INITIALIZE DriverEntry;

VOID CreateProcessNotifyRoutine(
    HANDLE ParentId,
    HANDLE ProcessId,
    BOOLEAN Create
);

//
// ZwQueryInformationProcess函数声明
// ProcessImageFileName = 27 (0x1B)
//
typedef enum _PROCESSINFOCLASS {
    ProcessBasicInformation = 0,
    ProcessQuotaLimits = 1,
    ProcessIoCounters = 2,
    ProcessVmCounters = 3,
    ProcessTimes = 4,
    ProcessBasePriority = 5,
    ProcessRaisePriority = 6,
    ProcessDebugPort = 7,
    ProcessExceptionPort = 8,
    ProcessAccessToken = 9,
    ProcessLdtInformation = 10,
    ProcessLdtSize = 11,
    ProcessDefaultHardErrorMode = 12,
    ProcessIoPortHandlers = 13,
    ProcessPooledUsageAndLimits = 14,
    ProcessWorkingSetWatch = 15,
    ProcessUserModeIOPL = 16,
    ProcessEnableAlignmentFaultFixup = 17,
    ProcessPriorityClass = 18,
    ProcessWx86Information = 19,
    ProcessHandleCount = 20,
    ProcessAffinityMask = 21,
    ProcessPriorityBoost = 22,
    ProcessDeviceMap = 23,
    ProcessSessionInformation = 24,
    ProcessForegroundInformation = 25,
    ProcessWow64Information = 26,
    ProcessImageFileName = 27,  // 获取完整映像文件路径
    ProcessLUIDDeviceMapsEnabled = 28,
    ProcessBreakOnTermination = 29,
    ProcessDebugObjectHandle = 30,
    ProcessDebugFlags = 31,
    ProcessHandleTracing = 32,
    ProcessIoPriority = 33,
    ProcessExecuteFlags = 34,
    ProcessTlsInformation = 35,
    ProcessCookie = 36,
    ProcessImageInformation = 37,
    ProcessCycleTime = 38,
    ProcessPagePriority = 39,
    ProcessInstrumentationCallback = 40,
    ProcessThreadStackAllocation = 41,
    ProcessWorkingSetWatchEx = 42,
    ProcessImageFileNameWin32 = 43,
    MaxProcessInfoClass
} PROCESSINFOCLASS;

//
// 外部函数声明
//
NTKERNELAPI
NTSTATUS
ZwQueryInformationProcess(
    _In_ HANDLE ProcessHandle,
    _In_ PROCESSINFOCLASS ProcessInformationClass,
    _Out_writes_bytes_(ProcessInformationLength) PVOID ProcessInformation,
    _In_ ULONG ProcessInformationLength,
    _Out_opt_ PULONG ReturnLength
);

/*******************************************************************************
 * 驱动入口点
 ******************************************************************************/
NTSTATUS
DriverEntry(
    _In_ PDRIVER_OBJECT DriverObject,
    _In_ PUNICODESTRING RegistryPath
)
{
    NTSTATUS status;
    
    UNREFERENCED_PARAMETER(RegistryPath);
    
    KdPrint(("ProcessNotifyDriver: DriverEntry called\n"));
    
    //
    // 设置驱动卸载例程
    //
    DriverObject->DriverUnload = DriverUnload;
    
    //
    // 注册进程创建/退出通知回调
    // 注意：此回调在PASSIVE_LEVEL运行，可以安全调用ZwQueryInformationProcess
    //
    status = PsSetCreateProcessNotifyRoutine(
        CreateProcessNotifyRoutine,
        FALSE  // FALSE表示注册，TRUE表示注销
    );
    
    if (!NT_SUCCESS(status)) {
        KdPrint(("ProcessNotifyDriver: Failed to register process notify routine, status = 0x%08X\n", status));
        return status;
    }
    
    KdPrint(("ProcessNotifyDriver: Process notify routine registered successfully\n"));
    
    return STATUS_SUCCESS;
}

/*******************************************************************************
 * 驱动卸载例程
 ******************************************************************************/
VOID
DriverUnload(
    _In_ PDRIVER_OBJECT DriverObject
)
{
    NTSTATUS status;
    
    UNREFERENCED_PARAMETER(DriverObject);
    
    KdPrint(("ProcessNotifyDriver: DriverUnload called\n"));
    
    //
    // 注销进程创建通知回调
    //
    status = PsSetCreateProcessNotifyRoutine(
        CreateProcessNotifyRoutine,
        TRUE  // TRUE表示注销
    );
    
    if (!NT_SUCCESS(status)) {
        KdPrint(("ProcessNotifyDriver: Failed to unregister process notify routine, status = 0x%08X\n", status));
    } else {
        KdPrint(("ProcessNotifyDriver: Process notify routine unregistered successfully\n"));
    }
}

/*******************************************************************************
 * 进程创建/退出通知回调函数
 * 
 * 参数：
 *   ParentId - 父进程ID
 *   ProcessId - 当前进程ID（创建时为新进程ID，退出时为结束进程ID）
 *   Create - TRUE表示进程创建，FALSE表示进程退出
 * 
 * IRQL: PASSIVE_LEVEL
 * 
 * 注意事项：
 * 1. 此回调在PASSIVE_LEVEL执行，可以安全调用ZwQueryInformationProcess
 * 2. 需要使用PagedPool分配内存来接收路径信息
 * 3. 必须正确处理UNICODE_STRING结构
 * 4. 需要在完成后释放所有分配的内存
 ******************************************************************************/
VOID
CreateProcessNotifyRoutine(
    HANDLE ParentId,
    HANDLE ProcessId,
    BOOLEAN Create
)
{
    NTSTATUS status;
    HANDLE hProcess = NULL;
    OBJECT_ATTRIBUTES objAttr;
    CLIENT_ID clientId;
    PUNICODE_STRING pImageFileName = NULL;
    ULONG returnLength = 0;
    ULONG bufferSize = 0;
    
    if (Create) {
        //
        // ===== 进程创建事件 =====
        //
        KdPrint(("ProcessNotifyDriver: Process CREATED - PID=%lu, ParentPID=%lu\n",
                 HandleToULong(ProcessId),
                 HandleToULong(ParentId)));
        
        //
        // 步骤1: 初始化CLIENT_ID结构以打开目标进程
        //
        clientId.UniqueProcess = ProcessId;
        clientId.UniqueThread = NULL;
        
        //
        // 步骤2: 初始化对象属性
        //
        InitializeObjectAttributes(
            &objAttr,
            NULL,
            OBJ_KERNEL_HANDLE | OBJ_CASE_INSENSITIVE,
            NULL,
            NULL
        );
        
        //
        // 步骤3: 打开目标进程句柄
        // 需要PROCESS_QUERY_INFORMATION访问权限来查询进程信息
        //
        status = ZwOpenProcess(
            &hProcess,
            PROCESS_QUERY_INFORMATION,
            &objAttr,
            &clientId
        );
        
        if (!NT_SUCCESS(status)) {
            KdPrint(("ProcessNotifyDriver: Failed to open process (PID=%lu), status = 0x%08X\n",
                     HandleToULong(ProcessId), status));
            return;
        }
        
        //
        // 步骤4: 第一次调用ZwQueryInformationProcess获取所需缓冲区大小
        // 传入NULL缓冲区和0长度，函数会返回STATUS_INFO_LENGTH_MISMATCH
        // 并在returnLength中返回所需的缓冲区大小
        //
        status = ZwQueryInformationProcess(
            hProcess,
            ProcessImageFileName,
            NULL,
            0,
            &returnLength
        );
        
        if (status != STATUS_INFO_LENGTH_MISMATCH && !NT_SUCCESS(status)) {
            KdPrint(("ProcessNotifyDriver: Failed to query buffer size, status = 0x%08X\n", status));
            ZwClose(hProcess);
            return;
        }
        
        //
        // 步骤5: 验证返回的缓冲区大小是否合理
        // UNICODE_STRING结构包含Length和Buffer，通常不会超过几KB
        //
        if (returnLength == 0 || returnLength > 4096) {
            KdPrint(("ProcessNotifyDriver: Invalid buffer size returned: %lu\n", returnLength));
            ZwClose(hProcess);
            return;
        }
        
        bufferSize = returnLength;
        
        //
        // 步骤6: 从PagedPool分配内存缓冲区
        // 注意：
        // - 使用PagedPool是因为我们在PASSIVE_LEVEL执行
        // - 如果在DISPATCH_LEVEL，必须使用NonPagedPool
        // - 分配的内存用于存储UNICODE_STRING结构及其缓冲区
        //
        pImageFileName = (PUNICODE_STRING)ExAllocatePoolWithTag(
            PagedPool,
            bufferSize,
            'gImI'  // 标签'IImg' (反向字节序)，用于内存泄漏调试
        );
        
        if (pImageFileName == NULL) {
            KdPrint(("ProcessNotifyDriver: Failed to allocate memory (%lu bytes)\n", bufferSize));
            ZwClose(hProcess);
            return;
        }
        
        //
        // 步骤7: 清零分配的内存，确保干净的初始状态
        //
        RtlZeroMemory(pImageFileName, bufferSize);
        
        //
        // 步骤8: 第二次调用ZwQueryInformationProcess获取实际的路径信息
        // 此时传入有效的缓冲区和大小
        //
        status = ZwQueryInformationProcess(
            hProcess,
            ProcessImageFileName,
            pImageFileName,
            bufferSize,
            &returnLength
        );
        
        if (!NT_SUCCESS(status)) {
            KdPrint(("ProcessNotifyDriver: Failed to query process image file name, status = 0x%08X\n", status));
            ExFreePoolWithTag(pImageFileName, 'gImI');
            ZwClose(hProcess);
            return;
        }
        
        //
        // 步骤9: 验证返回的UNICODE_STRING结构
        // 检查Length是否合理，以及Buffer指针是否有效
        //
        if (pImageFileName->Length > 0 && 
            pImageFileName->Length <= pImageFileName->MaximumLength &&
            pImageFileName->Buffer != NULL) {
            //
            // 成功获取到进程完整路径
            // 输出到调试器（可以使用DebugView查看）
            //
            KdPrint(("ProcessNotifyDriver: [SUCCESS] Process Image Path:\n"));
            KdPrint(("  PID: %lu\n", HandleToULong(ProcessId)));
            KdPrint(("  Parent PID: %lu\n", HandleToULong(ParentId)));
            KdPrint(("  Path Length: %u bytes\n", pImageFileName->Length));
            KdPrint(("  Path: %wZ\n", pImageFileName));  // %wZ用于格式化UNICODE_STRING
            
            //
            // 这里可以添加更多处理逻辑，例如：
            // - 将路径信息记录到日志
            // - 检查路径是否包含特定字符串
            // - 将信息传递给用户模式应用
            // - 实施进程白名单/黑名单策略
            //
            
        } else {
            KdPrint(("ProcessNotifyDriver: Invalid UNICODE_STRING structure received\n"));
            KdPrint(("  Length: %u, MaxLength: %u, Buffer: %p\n",
                     pImageFileName->Length,
                     pImageFileName->MaximumLength,
                     pImageFileName->Buffer));
        }
        
        //
        // 步骤10: 清理资源
        // 按照分配的相反顺序释放资源
        //
        
        // 释放PagedPool内存
        if (pImageFileName != NULL) {
            ExFreePoolWithTag(pImageFileName, 'gImI');
            pImageFileName = NULL;
        }
        
        // 关闭进程句柄
        if (hProcess != NULL) {
            ZwClose(hProcess);
            hProcess = NULL;
        }
        
    } else {
        //
        // ===== 进程退出事件 =====
        //
        KdPrint(("ProcessNotifyDriver: Process EXITED - PID=%lu\n",
                 HandleToULong(ProcessId)));
        
        //
        // 在进程退出时，进程对象仍然存在但可能无法再查询某些信息
        // 通常在这里执行清理操作，例如：
        // - 清理与该进程关联的数据结构
        // - 释放进程创建时分配的资源
        // - 更新进程统计信息
        //
        // 注意：不要在这里尝试打开进程句柄或查询进程信息，
        // 因为进程可能已经部分清理
        //
    }
}
