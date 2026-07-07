@echo off
chcp 65001 >nul 2>&1
set IP=192.168.4.1
set SAVE_DIR=dataset\auto
if not exist "%SAVE_DIR%" mkdir "%SAVE_DIR%"

echo =============================
echo   ESP32 自动拍照采集
echo =============================
echo.
echo 目标: %IP%
echo 保存: %SAVE_DIR%\
echo 按 Ctrl+C 停止
echo.

set count=0

:loop
set /a count+=1

:: 生成时间戳文件名
for /f "tokens=1-3 delims=:. " %%a in ("%time%") do set hh=%%a&set mm=%%b&set ss=%%c
set filename=%SAVE_DIR%\capture_%date:~0,4%%date:~5,2%%date:~8,2%_%hh%%mm%%ss%.jpg

:: 下载照片
curl -s -o "%filename%" http://%IP%/capture --max-time 3 --connect-timeout 2

:: 检查文件大小
if exist "%filename%" (
    for %%F in ("%filename%") do set size=%%~zF
    set /a kb=size/1024
    if !kb! gtr 0 (
        echo [%count%] OK !kb!KB
    ) else (
        del "%filename%" 2>nul
        echo [%count%] 失败
    )
) else (
    echo [%count%] 失败
)

:: 等1秒
ping -n 2 127.0.0.1 >nul
goto loop
