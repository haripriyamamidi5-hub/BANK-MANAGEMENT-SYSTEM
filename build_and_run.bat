@echo off
cd /d "%~dp0"
if not exist data mkdir data
gcc -std=c11 -Wall -Wextra -pedantic src\main.c -o nova_bank.exe
if errorlevel 1 (
  echo.
  echo Build failed. Check that GCC is installed and available in PATH.
  pause
  exit /b 1
)
echo.
echo Build successful. Starting NOVA BANK...
nova_bank.exe
pause
