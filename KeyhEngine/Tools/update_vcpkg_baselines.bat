@echo off
setlocal

set "SCRIPT_DIR=%~dp0"
set "MANIFEST_ROOT=%SCRIPT_DIR%"
set "VCPKG_CMD=%~1"

if "%VCPKG_CMD%"=="" (
    set "VCPKG_CMD=vcpkg"
)

where "%VCPKG_CMD%" >nul 2>&1
if errorlevel 1 (
    echo [vcpkg] Error: '%VCPKG_CMD%' was not found in PATH.
    echo [vcpkg] Usage: update_vcpkg_baselines.bat [vcpkg_executable]
    exit /b 1
)

echo [vcpkg] Updating baselines from "%MANIFEST_ROOT%"
"%VCPKG_CMD%" x-update-baseline --x-manifest-root="%MANIFEST_ROOT%"
if errorlevel 1 (
    echo [vcpkg] Failed to update baselines.
    exit /b %ERRORLEVEL%
)

echo [vcpkg] Baseline update completed.
exit /b 0
