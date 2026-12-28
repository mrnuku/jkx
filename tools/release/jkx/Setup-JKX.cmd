@echo off
rem Copyright (C) 2026 JKX
setlocal
powershell.exe -NoProfile -ExecutionPolicy Bypass -STA -File "%~dp0JKX.ps1" -Setup %*
if errorlevel 1 (pause & exit /b 1)
