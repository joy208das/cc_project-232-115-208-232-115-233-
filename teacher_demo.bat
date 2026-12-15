@echo off
setlocal
cd /d "%~dp0"
py -3 teacher_demo.py
if errorlevel 1 (
  echo.
  echo Demonstration reported a test failure.
  exit /b 1
)
echo.
echo Demonstration finished.
pause
