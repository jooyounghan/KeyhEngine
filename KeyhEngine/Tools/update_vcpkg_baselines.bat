@echo off
setlocal

set "SCRIPT_DIR=%~dp0"
set "VCPKG_CMD=%~1"
set "EXTERNAL_MANIFEST_PATH=%SCRIPT_DIR%..\External\vcpkg.json"
set "LEGACY_TOOLS_MANIFEST_PATH=%SCRIPT_DIR%..\Tools\vcpkg.json"

set "MANIFEST_ROOT="
if exist "%EXTERNAL_MANIFEST_PATH%" (
    for %%I in ("%SCRIPT_DIR%..\External") do set "MANIFEST_ROOT=%%~fI"
) else if exist "%SCRIPT_DIR%vcpkg.json" (
    for %%I in ("%SCRIPT_DIR%") do set "MANIFEST_ROOT=%%~fI"
) else if exist "%LEGACY_TOOLS_MANIFEST_PATH%" (
    for %%I in ("%SCRIPT_DIR%..\Tools") do set "MANIFEST_ROOT=%%~fI"
) else if exist "%SCRIPT_DIR%..\vcpkg.json" (
    for %%I in ("%SCRIPT_DIR%..") do set "MANIFEST_ROOT=%%~fI"
)

if "%MANIFEST_ROOT%"=="" (
    echo [vcpkg] Error: vcpkg.json was not found at "%EXTERNAL_MANIFEST_PATH%", "%LEGACY_TOOLS_MANIFEST_PATH%", the script directory, or its parent directory.
    exit /b 1
)

if "%VCPKG_CMD%"=="" (
    set "VCPKG_CMD=vcpkg"
)

set "VCPKG_EXE="
set "VCPKG_CMD_IS_PATH="
if not "%VCPKG_CMD:\=%"=="%VCPKG_CMD%" set "VCPKG_CMD_IS_PATH=1"
if not defined VCPKG_CMD_IS_PATH if not "%VCPKG_CMD:/=%"=="%VCPKG_CMD%" set "VCPKG_CMD_IS_PATH=1"
if not defined VCPKG_CMD_IS_PATH if "%VCPKG_CMD:~1,1%"==":" set "VCPKG_CMD_IS_PATH=1"

if defined VCPKG_CMD_IS_PATH goto :PROCESS_PATH

set "VCPKG_CMD_SANITIZED=%VCPKG_CMD%"
set "VCPKG_CMD_SANITIZED=%VCPKG_CMD_SANITIZED: =%"
set "VCPKG_CMD_SANITIZED=%VCPKG_CMD_SANITIZED:&=%"
set "VCPKG_CMD_SANITIZED=%VCPKG_CMD_SANITIZED:|=%"
set "VCPKG_CMD_SANITIZED=%VCPKG_CMD_SANITIZED:(=%"
set "VCPKG_CMD_SANITIZED=%VCPKG_CMD_SANITIZED:)=%"
set "VCPKG_CMD_SANITIZED=%VCPKG_CMD_SANITIZED:,=%"
set "VCPKG_CMD_SANITIZED=%VCPKG_CMD_SANITIZED:^=%"
set "VCPKG_CMD_SANITIZED=%VCPKG_CMD_SANITIZED:!=%"
set "VCPKG_CMD_SANITIZED=%VCPKG_CMD_SANITIZED:<=%"
set "VCPKG_CMD_SANITIZED=%VCPKG_CMD_SANITIZED:>=%"

if not "%VCPKG_CMD_SANITIZED%"=="%VCPKG_CMD%" (
    echo [vcpkg] Error: invalid command name '%VCPKG_CMD%'.
    echo [vcpkg] Use a bare executable name ^(e.g. vcpkg^) or an explicit file path.
    exit /b 1
)

set "VCPKG_LOOKUP_NAME=%VCPKG_CMD_SANITIZED%"
if /i "%VCPKG_LOOKUP_NAME:~-4%"==".exe" set "VCPKG_LOOKUP_NAME=%VCPKG_LOOKUP_NAME:~0,-4%"
if /i "%VCPKG_LOOKUP_NAME:~-4%"==".cmd" set "VCPKG_LOOKUP_NAME=%VCPKG_LOOKUP_NAME:~0,-4%"
if /i "%VCPKG_LOOKUP_NAME:~-4%"==".bat" set "VCPKG_LOOKUP_NAME=%VCPKG_LOOKUP_NAME:~0,-4%"

for /f "usebackq delims=" %%I in (`where "%VCPKG_LOOKUP_NAME%" 2^>nul`) do (
    if not defined VCPKG_EXE (
        for %%J in ("%%I") do (
            if /i "%%~xJ"==".exe" set "VCPKG_EXE=%%~fJ"
            if /i "%%~xJ"==".cmd" set "VCPKG_EXE=%%~fJ"
            if /i "%%~xJ"==".bat" set "VCPKG_EXE=%%~fJ"
            if "%%~xJ"=="" set "VCPKG_EXE=%%~fJ"
        )
    )
)
goto :END_CMD_CHECK

:PROCESS_PATH
set "VCPKG_PATH_INPUT=%VCPKG_CMD:"=%"
if "%VCPKG_PATH_INPUT:~1,1%"==":" (
    if not "%VCPKG_PATH_INPUT:~2,1%"=="\" (
        echo [vcpkg] Error: drive-relative paths are not supported: '%VCPKG_PATH_INPUT%'.
        echo [vcpkg] Use an absolute path like C:\path\to\vcpkg.exe or a relative path without drive prefix.
        exit /b 1
    )
)

if not exist "%VCPKG_PATH_INPUT%" goto :END_CMD_CHECK

for %%I in ("%VCPKG_PATH_INPUT%") do set "VCPKG_EXE=%%~fI"
set "VCPKG_PATH_EXT="
for %%I in ("%VCPKG_EXE%") do set "VCPKG_PATH_EXT=%%~xI"
if /i not "%VCPKG_PATH_EXT%"==".exe" if /i not "%VCPKG_PATH_EXT%"==".cmd" if /i not "%VCPKG_PATH_EXT%"==".bat" (
    echo [vcpkg] Error: unsupported executable extension '%VCPKG_PATH_EXT%' for '%VCPKG_EXE%'.
    echo [vcpkg] Supported extensions: .exe, .cmd, .bat
    exit /b 1
)

:END_CMD_CHECK

if "%VCPKG_EXE%"=="" (
    echo [vcpkg] Error: '%VCPKG_CMD%' was not found in PATH or as a file path.
    echo [vcpkg] Usage: update_vcpkg_baselines.bat [vcpkg_executable]
    exit /b 1
)

set "VCPKG_ROOT_DIR="
for %%I in ("%VCPKG_EXE%") do set "VCPKG_ROOT_DIR=%%~dpI"

if exist "%VCPKG_ROOT_DIR%bootstrap-vcpkg.bat" (
    echo [vcpkg] Bootstrapping vcpkg to ensure binary matches scripts...
    call "%VCPKG_ROOT_DIR%bootstrap-vcpkg.bat" -disableMetrics
    if not "%ERRORLEVEL%"=="0" (
        echo [vcpkg] Error: Failed to bootstrap vcpkg.
        exit /b %ERRORLEVEL%
    )
)

echo [vcpkg] Updating baselines from "%MANIFEST_ROOT%"
set "VCPKG_EXE_EXT="
for %%I in ("%VCPKG_EXE%") do set "VCPKG_EXE_EXT=%%~xI"
if /i "%VCPKG_EXE_EXT%"==".cmd" (
    call "%VCPKG_EXE%" x-update-baseline --x-manifest-root="%MANIFEST_ROOT%"
) else if /i "%VCPKG_EXE_EXT%"==".bat" (
    call "%VCPKG_EXE%" x-update-baseline --x-manifest-root="%MANIFEST_ROOT%"
) else if "%VCPKG_EXE_EXT%"=="" (
    cmd /c ""%VCPKG_EXE%" x-update-baseline --x-manifest-root="%MANIFEST_ROOT%""
) else (
    "%VCPKG_EXE%" x-update-baseline --x-manifest-root="%MANIFEST_ROOT%"
)
set "UPDATE_EXIT=%ERRORLEVEL%"
if not "%UPDATE_EXIT%"=="0" (
    echo [vcpkg] Failed to update baselines.
    exit /b %UPDATE_EXIT%
)

echo [vcpkg] Baseline update completed.
exit /b 0