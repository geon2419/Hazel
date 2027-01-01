@echo off
setlocal
set "action=%~1"
if not defined action set "action=vs2022"
if not "%~2"=="" exit /b 2
powershell.exe -NoProfile -File "%~dp0tools\setup-premake.ps1" -Action "%action%"
exit /b %errorlevel%
