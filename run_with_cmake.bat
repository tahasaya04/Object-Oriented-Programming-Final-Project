@echo off
echo Building Snakes and Ladders with CMake...
echo.

where cmake >nul 2>nul
if errorlevel 1 (
    echo CMake was not found.
    echo Install CMake or use run_game.bat instead.
    pause
    exit /b 1
)

where g++ >nul 2>nul
if errorlevel 1 (
    echo g++ was not found.
    echo Make sure MSYS2 UCRT64 bin is in PATH, for example:
    echo C:\msys64\ucrt64\bin
    pause
    exit /b 1
)

if exist build_cmake rmdir /s /q build_cmake
mkdir build_cmake

cmake -S . -B build_cmake -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER=g++
if errorlevel 1 (
    echo.
    echo CMake configure failed.
    echo Make sure the MinGW Makefiles generator is available.
    pause
    exit /b 1
)

cmake --build build_cmake
if errorlevel 1 (
    echo.
    echo CMake build failed. Check the compiler error above.
    pause
    exit /b 1
)

echo.
echo Build successful. Starting game...
game.exe
pause
