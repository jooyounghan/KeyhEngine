@echo off
setlocal

set "SCRIPT_DIR=%~dp0"
set "VCPKG_CMD=%~1"

set "MANIFEST_ROOT="
if exist "%SCRIPT_DIR%vcpkg.json" (
    for %%I in ("%SCRIPT_DIR%") do set "MANIFEST_ROOT=%%~fI"
) else if exist "%SCRIPT_DIR%..\vcpkg.json" (
    for %%I in ("%SCRIPT_DIR%..") do set "MANIFEST_ROOT=%%~fI"
)

if "%MANIFEST_ROOT%"=="" (
    echo [vcpkg] Error: vcpkg.json was not found next to this script or in its parent directory.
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

if defined VCPKG_CMD_IS_PATH (
    if exist "%VCPKG_CMD%" (
        for %%I in ("%VCPKG_CMD%") do set "VCPKG_EXE=%%~fI"
    )
) else (
    set "VCPKG_CMD_SANITIZED=%VCPKG_CMD%"
    set "VCPKG_CMD_SANITIZED=%VCPKG_CMD_SANITIZED: =%"
    set "VCPKG_CMD_SANITIZED=%VCPKG_CMD_SANITIZED:&=%"
    set "VCPKG_CMD_SANITIZED=%VCPKG_CMD_SANITIZED:|=%"
    set "VCPKG_CMD_SANITIZED=%VCPKG_CMD_SANITIZED:(=%"
    set "VCPKG_CMD_SANITIZED=%VCPKG_CMD_SANITIZED:)=%"
    set "VCPKG_CMD_SANITIZED=%VCPKG_CMD_SANITIZED:^=%"
    set "VCPKG_CMD_SANITIZED=%VCPKG_CMD_SANITIZED:<=%"
    set "VCPKG_CMD_SANITIZED=%VCPKG_CMD_SANITIZED:>=%"
    if not "%VCPKG_CMD_SANITIZED%"=="%VCPKG_CMD%" (
        echo [vcpkg] Error: invalid command name '%VCPKG_CMD%'.
        echo [vcpkg] Use a bare executable name (e.g. vcpkg) or an explicit file path.
        exit /b 1
    )

    for /f "usebackq delims=" %%I in (`where %VCPKG_CMD_SANITIZED%.exe 2^>nul`) do (
        if not defined VCPKG_EXE set "VCPKG_EXE=%%I"
    )
    if not defined VCPKG_EXE (
        for /f "usebackq delims=" %%I in (`where %VCPKG_CMD_SANITIZED% 2^>nul`) do (
            if not defined VCPKG_EXE set "VCPKG_EXE=%%I"
        )
    )
)

if "%VCPKG_EXE%"=="" (
    echo [vcpkg] Error: '%VCPKG_CMD%' was not found in PATH or as a file path.
    echo [vcpkg] Usage: update_vcpkg_baselines.bat [vcpkg_executable]
    exit /b 1
)

echo [vcpkg] Updating baselines from "%MANIFEST_ROOT%"
"%VCPKG_EXE%" x-update-baseline --x-manifest-root="%MANIFEST_ROOT%"
set "UPDATE_EXIT=%ERRORLEVEL%"
if not "%UPDATE_EXIT%"=="0" (
    echo [vcpkg] Failed to update baselines.
    exit /b %UPDATE_EXIT%
)

echo [vcpkg] Baseline update completed.
exit /b 0
