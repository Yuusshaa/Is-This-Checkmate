@echo off
setlocal
cd /d "%~dp0"
if not defined RAYLIB_ROOT set "RAYLIB_ROOT=C:\raylib"
set "PATH=%RAYLIB_ROOT%\w64devkit\bin;%PATH%"
set "RAY=%RAYLIB_ROOT%\raylib\src"
set "FLAGS=-std=c++17 -Wall -Wextra -O2 -static"
g++ %FLAGS% position.cpp moves.cpp engine.cpp tests.cpp -o tests.exe || exit /b 1
tests.exe || exit /b 1
g++ %FLAGS% position.cpp moves.cpp engine.cpp evaluation_tests.cpp -o evaluation_tests.exe || exit /b 1
evaluation_tests.exe > scores.txt || exit /b 1
type scores.txt
g++ %FLAGS% -I"%RAY%" position.cpp moves.cpp engine.cpp session.cpp gui.cpp home.cpp audio.cpp cutscene.cpp main.cpp "%RAY%\libraylib.a" -lopengl32 -lgdi32 -lwinmm -mwindows -o "Is This Checkmate.exe" || exit /b 1
echo "Is This Checkmate.exe" is ready.
