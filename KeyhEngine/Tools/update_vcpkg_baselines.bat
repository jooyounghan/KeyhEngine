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

set "VCPKG_EXE=%VCPKG_CMD%"
if exist "%VCPKG_CMD%" (
    goto :vcpkg_ready
)

where "%VCPKG_CMD%" >nul 2>&1
if errorlevel 1 (
    echo [vcpkg] Error: '%VCPKG_CMD%' was not found in PATH or as a file path.
    echo [vcpkg] Usage: update_vcpkg_baselines.bat [vcpkg_executable]
    exit /b 1
)

:vcpkg_ready

echo [vcpkg] Updating baselines from "%MANIFEST_ROOT%"
"%VCPKG_EXE%" x-update-baseline --x-manifest-root="%MANIFEST_ROOT%"
set "UPDATE_EXIT=%ERRORLEVEL%"
if not "%UPDATE_EXIT%"=="0" (
    echo [vcpkg] Failed to update baselines.
    exit /b %UPDATE_EXIT%
)

echo [vcpkg] Baseline update completed.
exit /b 0
