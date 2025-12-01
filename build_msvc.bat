@echo off
setlocal enabledelayedexpansion

:: Ensure we are in the script's directory
cd /d "%~dp0"

echo [INFO] Starting Build Process for MSVC...

:: 1. Check if cl.exe is already available
where cl >nul 2>nul
if %ERRORLEVEL% EQU 0 (
    echo [INFO] cl.exe found in PATH.
    goto build
)

:: 2. Try to find vcvarsall.bat using vswhere (most reliable for VS2017+)
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "!VSWHERE!" (
    for /f "usebackq tokens=*" %%i in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
        set "VS_INSTALL_PATH=%%i"
    )
)

if defined VS_INSTALL_PATH (
    echo [INFO] Found Visual Studio at: !VS_INSTALL_PATH!
    set "VCVARS=!VS_INSTALL_PATH!\VC\Auxiliary\Build\vcvarsall.bat"
    if exist "!VCVARS!" (
        echo [INFO] Initializing MSVC environment...
        call "!VCVARS!" x64
        goto build
    )
)

:: 3. Fallback to hardcoded paths if vswhere fails or not found
set "PossiblePaths=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat;C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvarsall.bat;C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvarsall.bat;C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvarsall.bat"

for %%p in ("%PossiblePaths:;=" "%") do (
    if exist %%p (
        echo [INFO] Found vcvarsall.bat at %%p
        call %%p x64
        goto build
    )
)

echo [ERROR] Could not find Visual Studio MSVC compiler.
echo [TIP] Please run this script from a "Developer Command Prompt for VS".
exit /b 1

:build
if not exist bin mkdir bin

echo [INFO] Compiling...
:: /Zi = Debug Info, /Od = Disable Optimization (for debug), /MDd = Debug Runtime
cl /nologo /Zi /Od /MDd /Fe:bin\htkis_server.exe src\main.c src\dhcp.c src\dns.c /Iinclude ws2_32.lib iphlpapi.lib

if %ERRORLEVEL% EQU 0 (
    echo [SUCCESS] Build complete. Executable: bin\htkis_server.exe
) else (
    echo [ERROR] Compilation failed.
)
exit /b %ERRORLEVEL%