@echo off
echo Attempting to build htkis_server...

echo Checking for GCC...
where gcc >nul 2>nul
if %ERRORLEVEL% EQU 0 (
    echo GCC found. Building...
    if not exist bin mkdir bin
    gcc src/main.c src/dhcp.c src/dns.c -o bin/htkis_server.exe -Iinclude -lws2_32 -liphlpapi
    if %ERRORLEVEL% EQU 0 (
        echo Build successful! Executable is in bin\htkis_server.exe
    ) else (
        echo Build failed.
    )
    goto end
)

echo GCC not found. Checking for CL (MSVC)...
where cl >nul 2>nul
if %ERRORLEVEL% EQU 0 (
    echo MSVC found. Building...
    if not exist bin mkdir bin
    cl /Zi /Fe:bin\htkis_server.exe src\main.c src\dhcp.c src\dns.c /Iinclude ws2_32.lib iphlpapi.lib
    if %ERRORLEVEL% EQU 0 (
        echo Build successful! Executable is in bin\htkis_server.exe
    ) else (
        echo Build failed.
    )
    goto end
)

echo.
echo Error: No C compiler found (gcc or cl).
echo Please install MinGW (for GCC) or Visual Studio Build Tools (for CL).
echo.

:end
pause