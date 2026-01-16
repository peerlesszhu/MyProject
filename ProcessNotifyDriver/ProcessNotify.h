/*******************************************************************************
 * ProcessNotify.h
 * 
 * 进程通知驱动头文件
 * 包含常量定义、结构体声明和辅助宏
 ******************************************************************************/

#ifndef _PROCESS_NOTIFY_H_
#define _PROCESS_NOTIFY_H_

//
// 驱动版本信息
//
#define DRIVER_VERSION_MAJOR    1
#define DRIVER_VERSION_MINOR    0
#define DRIVER_VERSION_BUILD    0

//
// 内存池标签
// 用于内存分配跟踪和调试
//
#define POOL_TAG_IMAGE_NAME     'gImI'  // 'IImg' - 进程映像名称缓冲区

//
// 最大路径长度限制
// Windows最大路径通常为260字符(MAX_PATH)，但NTFS支持更长的路径
//
#define MAX_IMAGE_PATH_LENGTH   4096

//
// 调试宏
// 可以通过编译选项控制是否启用详细调试输出
//
#ifdef DBG
    #define DEBUG_PRINT(fmt, ...)   KdPrint(("ProcessNotifyDriver: " fmt, ##__VA_ARGS__))
#else
    #define DEBUG_PRINT(fmt, ...)   ((void)0)
#endif

//
// 错误处理宏
//
#define CHECK_STATUS(status, msg) \
    if (!NT_SUCCESS(status)) { \
        KdPrint(("ProcessNotifyDriver: %s failed, status = 0x%08X\n", msg, status)); \
        goto cleanup; \
    }

#endif // _PROCESS_NOTIFY_H_
