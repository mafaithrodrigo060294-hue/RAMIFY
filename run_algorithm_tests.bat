@echo off
setlocal
if "%RAYLIB_PATH%"=="" set "RAYLIB_PATH=C:\raylib\raylib"
if not exist "%RAYLIB_PATH%\src\raylib.h" (
    echo ERROR: Set RAYLIB_PATH to your raylib 6.2 folder.
    exit /b 1
)
if not exist build mkdir build
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -I"%RAYLIB_PATH%\src" ^
  tests\maze_algorithm_tests.c src\maze_generation.c src\spawn_point.c ^
  -o build\maze_algorithm_tests.exe
if errorlevel 1 exit /b 1
build\maze_algorithm_tests.exe
endlocal
