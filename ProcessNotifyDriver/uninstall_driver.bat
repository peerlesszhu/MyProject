@echo off
REM ============================================================================
REM 驱动卸载脚本
REM 需要管理员权限运行
REM ============================================================================

echo ========================================
echo Process Notify Driver 卸载脚本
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

echo [1] 停止驱动服务...
sc stop ProcessNotify
if %errorLevel% neq 0 (
    echo [警告] 停止服务失败（可能未运行）
) else (
    echo [成功] 服务已停止
)

timeout /t 2 /nobreak >nul

echo.
echo [2] 删除驱动服务...
sc delete ProcessNotify
if %errorLevel% neq 0 (
    echo [错误] 删除服务失败
    pause
    exit /b 1
) else (
    echo [成功] 服务已删除
)

echo.
echo ========================================
echo 驱动卸载完成！
echo ========================================
echo.
pause
