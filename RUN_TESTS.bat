@echo off
setlocal
cd /d "%~dp0"
where g++ >nul 2>&1
if errorlevel 1 (
  echo g++ is not in PATH. Install a C++17-capable compiler.
  pause
  exit /b 1
)
g++ -std=c++17 -O2 -Wall -Wextra src\main.cpp -o payfix-tests.exe -lws2_32
if errorlevel 1 (
  pause
  exit /b 1
)
payfix-tests.exe --test
set "RESULT=%ERRORLEVEL%"
pause
exit /b %RESULT%
