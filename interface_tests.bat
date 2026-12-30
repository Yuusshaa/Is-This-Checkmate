@echo off
setlocal
cd /d "%~dp0"
if not defined RAYLIB_ROOT set "RAYLIB_ROOT=C:\raylib"
set "PATH=%RAYLIB_ROOT%\w64devkit\bin;%PATH%"
set "RAY=%RAYLIB_ROOT%\raylib\src"
set "RUN=%TEMP%\checkmate-%RANDOM%-%RANDOM%"
mkdir "%RUN%" || exit /b 1
xcopy assets "%RUN%\assets\" /E /I /Q >nul || exit /b 1
g++ -std=c++17 -O1 -static -I"%RAY%" position.cpp moves.cpp engine.cpp session.cpp audio.cpp interface_tests.cpp "%RAY%\libraylib.a" -lopengl32 -lgdi32 -lwinmm -o "%RUN%\check.exe" || exit /b 1
echo Test folder %RUN%
"%RUN%\check.exe"
exit /b %errorlevel%
