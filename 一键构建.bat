@echo off
chcp 65001 >nul 2>&1
title AutoTune Rack - 一键构建

echo.
echo  ╔══════════════════════════════════════════════════╗
echo  ║     AutoTune Rack - 实时自动调音 VST3 插件       ║
echo  ║           Windows 一键构建脚本                    ║
echo  ╚══════════════════════════════════════════════════╝
echo.

:: ── 检查 CMake ────────────────────────────────────────
where cmake >nul 2>&1
if %errorlevel% neq 0 (
    echo  [X] 未找到 CMake
    echo.
    echo  请安装 CMake：https://cmake.org/download/
    echo  安装时勾选 "Add CMake to the system PATH"
    echo.
    pause & exit /b 1
)
echo  [OK] CMake

:: ── 检查 VS / MSVC ────────────────────────────────────
set "VS_PATH="
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -property installationPath 2^>nul`) do (
    set "VS_PATH=%%i"
)

if "%VS_PATH%"=="" (
    echo  [X] 未找到 Visual Studio
    echo.
    echo  请安装 VS 2022 Community（免费）：
    echo  https://visualstudio.microsoft.com/vs/community/
    echo  勾选 "使用 C++ 的桌面开发"
    echo.
    pause & exit /b 1
)
echo  [OK] Visual Studio: %VS_PATH%
echo  [OK] 初始化 MSVC 环境 ...
call "%VS_PATH%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1

:: ── 检查 JUCE 是否就绪 ─────────────────────────────────
if not exist "third_party\JUCE\CMakeLists.txt" (
    echo  [X] JUCE 框架文件缺失！
    echo  请确认 third_party\JUCE\ 目录存在
    pause & exit /b 1
)
echo  [OK] JUCE 框架

echo.
echo  ─── 开始构建 ───
echo.

:: ── 清理旧构建 ────────────────────────────────────────
if exist "build" rmdir /s /q build

:: ── CMake 配置 ─────────────────────────────────────────
echo  [1/2] CMake 配置 ...
cmake -B build -G "Visual Studio 17 2022" -A x64 >nul 2>&1
if %errorlevel% neq 0 (
    echo  [!] VS2022 失败，尝试 VS2019 ...
    cmake -B build -G "Visual Studio 16 2019" -A x64 >nul 2>&1
    if %errorlevel% neq 0 (
        echo  [X] CMake 配置失败
        pause & exit /b 1
    )
)
echo  [OK] 配置完成

:: ── 编译 ──────────────────────────────────────────────
echo  [2/2] 编译（Release）...
cmake --build build --config Release
if %errorlevel% neq 0 (
    echo  [X] 编译失败！请截图错误信息
    pause & exit /b 1
)

:: ── 安装到系统 VST3 目录 ──────────────────────────────
set "VST3_DIR=%CommonProgramFiles%\VST3"
if not exist "%VST3_DIR%" mkdir "%VST3_DIR%"
copy /Y "build\AutoTuneRack_artefacts\Release\VST3\AutoTune Rack.vst3" "%VST3_DIR%\" >nul 2>&1

echo.
echo  ╔══════════════════════════════════════════════════╗
echo  ║           构建成功！                              ║
echo  ╚══════════════════════════════════════════════════╝
echo.
echo  VST3 插件位置:
echo    %VST3_DIR%\AutoTune Rack.vst3
echo.
echo  在 Monster Audio 中使用:
echo    1. 打开 Monster Audio
echo    2. 设置 - VST 插件管理 - 扫描插件
echo    3. 机架轨道 - 插入效果 - 加载 "AutoTune Rack"
echo.
echo  快速设置参考:
echo    T-Pain 机器人: Retune Speed=0, Correction=100%%
echo    自然修正:     Retune Speed=30, Correction=80%%, Formant=ON
echo.

pause
