@echo off
setlocal
where.exe node.exe >nul 2>&1
if not errorlevel 1 (
    node.exe "%~dp0bridge.cjs" %*
    exit /b
)
set "runtime=%USERPROFILE%\.cache\codex-runtimes\codex-primary-runtime\dependencies\node\bin\node.exe"
if not exist "%runtime%" (
    echo Node.js not found. Install Node.js and restart PowerShell.
    exit /b 1
)
"%runtime%" "%~dp0bridge.cjs" %*
