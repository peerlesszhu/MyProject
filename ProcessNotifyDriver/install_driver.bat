@echo off
REM ============================================================================
REM 驱动安装和测试脚本
REM 需要管理员权限运行
REM ============================================================================

echo ========================================
echo Process Notify Driver 安装脚本
echo ========================================
echo.

REM 检查管理员权限
net session >nul 2>&1
if %errorLevel% neq 0 (
    echo [错误] 此脚本需要管理员权限！
    echo 请右键点击脚本，选择"以管理员身份运行"
    pause
    exit /b 1
)

echo [1] 检查测试签名模式...
bcdedit /enum {current} | find "testsigning" | find "Yes" >nul
if %errorLevel% neq 0 (
    echo [警告] 测试签名模式未启用
    echo [操作] 正在启用测试签名模式...
    bcdedit /set testsigning on
    if %errorLevel% equ 0 (
        echo [成功] 测试签名已启用，需要重启系统生效
        echo.
        set /p "REBOOT=是否立即重启系统？(Y/N): "
        if /i "%REBOOT%"=="Y" (
            shutdown /r /t 10 /c "重启以启用驱动测试签名模式"
            exit /b 0
        ) else (
            echo 请手动重启系统后再次运行此脚本
            pause
            exit /b 0
        )
    ) else (
        echo [错误] 无法启用测试签名模式
        pause
        exit /b 1
    )
) else (
    echo [成功] 测试签名模式已启用
)

echo.
echo [2] 检查驱动文件...
if not exist "ProcessNotify.sys" (
    echo [错误] 找不到 ProcessNotify.sys 文件
    echo 请先编译驱动程序
    pause
    exit /b 1
)
echo [成功] 驱动文件存在

echo.
echo [3] 停止并删除旧服务...
sc query ProcessNotify >nul 2>&1
if %errorLevel% equ 0 (
    echo [操作] 停止旧服务...
    sc stop ProcessNotify >nul 2>&1
    timeout /t 2 /nobreak >nul
    echo [操作] 删除旧服务...
    sc delete ProcessNotify >nul 2>&1
    timeout /t 2 /nobreak >nul
)

echo.
echo [4] 创建驱动服务...
sc create ProcessNotify type= kernel binPath= "%CD%\ProcessNotify.sys"
if %errorLevel% neq 0 (
    echo [错误] 创建服务失败
    pause
    exit /b 1
)
echo [成功] 服务创建成功

echo.
echo [5] 启动驱动服务...
sc start ProcessNotify
if %errorLevel% neq 0 (
    echo [错误] 启动服务失败
    echo 提示：请检查驱动签名和系统日志
    pause
    exit /b 1
)
echo [成功] 驱动已启动

echo.
echo ========================================
echo 驱动安装完成！
echo ========================================
echo.
echo 使用说明：
echo 1. 下载并运行 DebugView (https://live.sysinternals.com)
echo 2. 在 DebugView 中启用 "Capture Kernel" 选项
echo 3. 启动任何程序（如 notepad.exe）
echo 4. 在 DebugView 中查看进程路径输出
echo.
echo 卸载驱动：
echo   sc stop ProcessNotify
echo   sc delete ProcessNotify
echo.
pause
