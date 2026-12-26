@echo off
setlocal
cd /d "%~dp0"
title Attendify - ITE 14
if not exist attendify.exe call build.bat
if not exist attendify.exe goto failed
attendify.exe
if not errorlevel 1 exit /b 0
:failed
pause
exit /b 1
