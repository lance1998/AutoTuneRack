@echo off
chcp 65001 >nul 2>&1
title AutoTune Rack - Windows 一键构建脚本

echo ═══════════════════════════════════════════════════════════
echo   AutoTune Rack - 实时自动调音 VST3 插件
echo   Windows 一键构建脚本
echo ═══════════════════════════════════════════════════════════
echo.

:: ── 1. 检查 CMake ────────────────────────────────────────
where cmake >nul 2>&1
if %errorlevel% neq 0 (
    echo [错误] 未找到 CMake！
    echo.
    echo 请先安装 CMake 3.22+ ：
    echo   https://cmake.org/download/
    echo 安装时勾选 "Add CMake to the system PATH"
    echo.
    pause
    exit /b 1
)
echo [OK] CMake 已安装

:: ── 2. 检查 Visual Studio / MSVC ────────────────────────
where cl >nul 2>&1
if %errorlevel% neq 0 (
    echo [提示] 正在查找 Visual Studio ...
    
    :: 尝试使用 vswhere 找到 VS
    set "VS_FOUND=0"
    for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -property installationPath 2^>nul`) do (
        set "VS_PATH=%%i"
        set "VS_FOUND=1"
    )
    
    if "%VS_FOUND%"=="0" (
        echo [错误] 未找到 Visual Studio！
        echo.
        echo 请先安装 Visual Studio 2022（免费 Community 版即可）：
        echo   https://visualstudio.microsoft.com/vs/community/
        echo 安装时勾选 "使用 C++ 的桌面开发" 工作负载
        echo.
        pause
        exit /b 1
    )
    
    echo [OK] 找到 Visual Studio: %VS_PATH%
    echo [提示] 初始化 MSVC 编译环境 ...
    call "%VS_PATH%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
    if %errorlevel% neq 0 (
        echo [错误] 无法初始化 MSVC 编译环境
        pause
        exit /b 1
    )
) else (
    echo [OK] MSVC 编译器已就绪
)

:: ── 3. 检查 Git ──────────────────────────────────────────
where git >nul 2>&1
if %errorlevel% neq 0 (
    echo [错误] 未找到 Git！
    echo   https://git-scm.com/download/win
    pause
    exit /b 1
)
echo [OK] Git 已安装

echo.
echo ═══════════════════════════════════════════════════════════
echo   开始构建 AutoTune Rack VST3 ...
echo ═══════════════════════════════════════════════════════════
echo.

:: ── 4. 初始化 JUCE 子模块 ────────────────────────────────
if not exist "third_party\JUCE\CMakeLists.txt" (
    echo [步骤 1/3] 下载 JUCE 框架（约 200MB，可能需要几分钟）...
    git submodule update --init --recursive
    if %errorlevel% neq 0 (
        echo [错误] JUCE 下载失败，请检查网络连接
        pause
        exit /b 1
    )
    echo [OK] JUCE 下载完成
) else (
    echo [步骤 1/3] JUCE 已就绪，跳过下载
)

:: ── 5. CMake 配置 ───────────────────────────────────────
echo [步骤 2/3] CMake 配置 ...
if exist "build" rmdir /s /q build

cmake -B build -G "Visual Studio 17 2022" -A x64
if %errorlevel% neq 0 (
    echo.
    echo [提示] VS2022 生成器失败，尝试 VS2019 ...
    cmake -B build -G "Visual Studio 16 2019" -A x64
    if %errorlevel% neq 0 (
        echo [错误] CMake 配置失败！
        echo.
        echo 请确认已安装 Visual Studio 2019/2022 并勾选了 C++ 工作负载
        pause
        exit /b 1
    )
)
echo [OK] CMake 配置完成

:: ── 6. 编译 ─────────────────────────────────────────────
echo [步骤 3/3] 编译中（Release 模式）...
cmake --build build --config Release
if %errorlevel% neq 0 (
    echo [错误] 编译失败！
    echo.
    echo 请将错误信息截图反馈
    pause
    exit /b 1
)
echo [OK] 编译完成！

:: ── 7. 复制到系统 VST3 目录 ──────────────────────────────
set "VST3_DIR=%CommonProgramFiles%\VST3"
if not exist "%VST3_DIR%" mkdir "%VST3_DIR%"

copy /Y "build\AutoTuneRack_artefacts\Release\VST3\AutoTune Rack.vst3" "%VST3_DIR%\" >nul 2>&1
if %errorlevel% equ 0 (
    echo.
    echo ═══════════════════════════════════════════════════════════
    echo   构建成功！
    echo ═══════════════════════════════════════════════════════════
    echo.
    echo   VST3 插件已安装到: %VST3_DIR%\AutoTune Rack.vst3
    echo.
    echo   使用方法：
    echo   1. 打开 Monster Audio
    echo   2. 进入 设置 - VST 插件管理 - 扫描插件
    echo   3. 在机架轨道的插入效果中加载 "AutoTune Rack"
    echo.
    echo   构建产物位置：
    echo   VST3:  build\AutoTuneRack_artefacts\Release\VST3\AutoTune Rack.vst3
    echo.
) else (
    echo.
    echo [OK] 编译成功！
    echo.
    echo   VST3 文件位置：
    echo   build\AutoTuneRack_artefacts\Release\VST3\AutoTune Rack.vst3
    echo.
    echo   手动复制到: %VST3_DIR%\
)

pause
