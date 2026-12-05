@echo off
setlocal

REM RAMIFY Windows build helper for MinGW-w64 + raylib 6.2.
REM Set RAYLIB_PATH to your raylib folder if it is not C:\raylib\raylib.
if "%RAYLIB_PATH%"=="" set "RAYLIB_PATH=C:\raylib\raylib"

if not exist "%RAYLIB_PATH%\src\raylib.h" (
    echo ERROR: raylib.h was not found at "%RAYLIB_PATH%\src\raylib.h".
    echo Set RAYLIB_PATH to your raylib 6.2 installation folder.
    exit /b 1
)

set "RAYLIB_LIB_DIR=%RAYLIB_PATH%\src"
if exist "%RAYLIB_PATH%\lib\libraylib.a" set "RAYLIB_LIB_DIR=%RAYLIB_PATH%\lib"
if exist "%RAYLIB_PATH%\lib\raylib.dll.a" set "RAYLIB_LIB_DIR=%RAYLIB_PATH%\lib"

where gcc >nul 2>nul
if errorlevel 1 (
    echo ERROR: gcc was not found. Install/configure MinGW-w64 and add gcc to PATH.
    exit /b 1
)

if not exist build mkdir build

gcc -std=c11 -O2 -Wall -Wextra -Wpedantic ^
  -Iinclude -I"%RAYLIB_PATH%\src" ^
  main.c ^
  src\game.c src\maze_generation.c src\spawn_point.c src\fog_of_war.c ^
  src\player_movement.c src\level.c src\ui.c src\enemy_ai.c ^
  src\save_system.c src\audio.c src\rendering.c ^
  -L"%RAYLIB_LIB_DIR%" -lraylib -lopengl32 -lgdi32 -lwinmm -lm ^
  -o build\RAMIFY.exe

if errorlevel 1 (
    echo.
    echo BUILD FAILED. Read the compiler messages above.
    exit /b 1
)

echo.
echo Build successful: build\RAMIFY.exe
echo Run it from the project root so assets and saves paths work.
endlocal
