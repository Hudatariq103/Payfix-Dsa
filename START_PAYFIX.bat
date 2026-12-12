@echo off
setlocal
cd /d "%~dp0"
echo ==================================================
echo   PayFix - C++17 DSA Web Application
echo ==================================================
where g++ >nul 2>&1
if errorlevel 1 (
  echo ERROR: g++ was not found in PATH.
  echo Install a C++17-capable MinGW-w64 compiler and reopen this window.
  echo See README.md for the CMake / Visual Studio alternative.
  pause
  exit /b 1
)
echo Compiling C++ backend...
g++ -std=c++17 -O2 -Wall -Wextra src\main.cpp -o payfix.exe -lws2_32
if errorlevel 1 (
  echo Build failed. Read the compiler messages above.
  pause
  exit /b 1
)
set "PORT=8080"
if not "%~1"=="" set "PORT=%~1"
echo.
echo Open http://127.0.0.1:%PORT% in Chrome or Edge.
echo Keep this window open while using the website.
echo.
payfix.exe %PORT%
echo.
pause
