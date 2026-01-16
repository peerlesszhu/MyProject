/*******************************************************************************
 * ProcessNotify_Simple.c
 * 
 * 简化版进程创建通知驱动 - 适合初学者学习
 * 
 * 核心功能：
 * 1. 注册进程创建回调
 * 2. 使用ZwQueryInformationProcess获取进程路径
 * 3. 基本的错误处理
 ******************************************************************************/

#include <ntddk.h>
#include <ntifs.h>

//
// 函数原型
//
DRIVER_UNLOAD DriverUnload;
VOID ProcessCallback(HANDLE ParentId, HANDLE ProcessId, BOOLEAN Create);

//
// ZwQueryInformationProcess声明
//
typedef enum _PROCESSINFOCLASS {
    ProcessImageFileName = 27
} PROCESSINFOCLASS;

NTSTATUS ZwQueryInformationProcess(
    HANDLE ProcessHandle,
    PROCESSINFOCLASS ProcessInformationClass,
    PVOID ProcessInformation,
    ULONG ProcessInformationLength,
    PULONG ReturnLength
);

/*******************************************************************************
 * 驱动入口
 ******************************************************************************/
NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODESTRING RegistryPath)
{
    UNREFERENCED_PARAMETER(RegistryPath);
    
    KdPrint(("简化版进程监控驱动：加载中...\n"));
    
    DriverObject->DriverUnload = DriverUnload;
    
    // 注册回调
    NTSTATUS status = PsSetCreateProcessNotifyRoutine(ProcessCallback, FALSE);
    if (NT_SUCCESS(status)) {
        KdPrint(("回调注册成功！\n"));
    }
    
    return status;
}

/*******************************************************************************
 * 驱动卸载
 ******************************************************************************/
VOID DriverUnload(PDRIVER_OBJECT DriverObject)
{
    UNREFERENCED_PARAMETER(DriverObject);
    
    PsSetCreateProcessNotifyRoutine(ProcessCallback, TRUE);
    KdPrint(("简化版进程监控驱动：已卸载\n"));
}

/*******************************************************************************
 * 进程创建回调 - 简化版实现
 ******************************************************************************/
VOID ProcessCallback(HANDLE ParentId, HANDLE ProcessId, BOOLEAN Create)
{
    // 只处理进程创建事件
    if (!Create) {
        return;
    }
    
    HANDLE hProcess = NULL;
    PUNICODE_STRING pPath = NULL;
    ULONG size = 0;
    
    // 1. 打开进程
    OBJECT_ATTRIBUTES objAttr;
    CLIENT_ID clientId;
    
    InitializeObjectAttributes(&objAttr, NULL, OBJ_KERNEL_HANDLE, NULL, NULL);
    clientId.UniqueProcess = ProcessId;
    clientId.UniqueThread = NULL;
    
    NTSTATUS status = ZwOpenProcess(&hProcess, PROCESS_QUERY_INFORMATION, 
                                     &objAttr, &clientId);
    if (!NT_SUCCESS(status)) {
        goto cleanup;
    }
    
    // 2. 查询所需缓冲区大小
    ZwQueryInformationProcess(hProcess, ProcessImageFileName, NULL, 0, &size);
    
    if (size == 0 || size > 4096) {
        goto cleanup;
    }
    
    // 3. 分配内存
    pPath = (PUNICODE_STRING)ExAllocatePoolWithTag(PagedPool, size, 'pmiS');
    if (pPath == NULL) {
        goto cleanup;
    }
    
    // 4. 获取路径
    status = ZwQueryInformationProcess(hProcess, ProcessImageFileName, 
                                        pPath, size, &size);
    if (!NT_SUCCESS(status)) {
        goto cleanup;
    }
    
    // 5. 输出信息
    if (pPath->Length > 0 && pPath->Buffer != NULL) {
        KdPrint(("新进程启动 - PID:%lu, 父PID:%lu\n", 
                 HandleToULong(ProcessId), HandleToULong(ParentId)));
        KdPrint(("路径: %wZ\n", pPath));
    }
    
cleanup:
    // 6. 清理资源
    if (pPath != NULL) {
        ExFreePoolWithTag(pPath, 'pmiS');
    }
    if (hProcess != NULL) {
        ZwClose(hProcess);
    }
}
