@echo off
REM Quick Windows build using a MinGW-w64 g++ on PATH.
REM Output: build\af_select.exe

setlocal
set OUT_DIR=build
if not exist %OUT_DIR% mkdir %OUT_DIR%

g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic ^
    -static-libgcc -static-libstdc++ ^
    src/main.cpp src/image.cpp src/sharpness.cpp ^
    -I third_party -I src ^
    -o %OUT_DIR%\af_select.exe

if %ERRORLEVEL% NEQ 0 (
    echo Build failed.
    exit /b %ERRORLEVEL%
)
echo Built %OUT_DIR%\af_select.exe
