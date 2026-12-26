@echo off
setlocal
cd /d "%~dp0"
if exist "%USERPROFILE%\CodeBlocks\MinGW\bin\gcc.exe" set "PATH=%USERPROFILE%\CodeBlocks\MinGW\bin;%PATH%"
if exist "%ProgramFiles%\CodeBlocks\MinGW\bin\gcc.exe" set "PATH=%ProgramFiles%\CodeBlocks\MinGW\bin;%PATH%"
where gcc >nul 2>&1
if errorlevel 1 (
  echo GCC missing. Install Code::Blocks with MinGW or add GCC to PATH.
  exit /b 1
)
gcc -std=c99 -O2 -Wall -Wextra -Wpedantic -Iinclude src/*.c -o attendify.exe
if errorlevel 1 exit /b 1
attendify.exe --test
exit /b %errorlevel%
