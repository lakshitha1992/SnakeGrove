@echo off
setlocal
cd /d "%~dp0"
where gcc.exe >nul 2>nul
if errorlevel 1 goto :missing
where windres.exe >nul 2>nul
if errorlevel 1 goto :missing
gcc -dumpmachine | findstr /i "x86_64-w64-mingw32" >nul
if errorlevel 1 goto :missing
echo Building Snake Grove for Windows x64...
windres grove.rc -O coff -o resource.o
if errorlevel 1 goto :failed
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -municode -mwindows -static -s -o SnakeGrove.exe windows.c update.c about.c cJSON.c game.c app.c save.c sound.c art.c board.c pixel.c ui.c resource.o -lgdi32 -luser32 -lshell32 -lwinmm -lwinhttp -lcrypt32 -lm
if errorlevel 1 goto :failed
echo Built "%CD%\SnakeGrove.exe"
exit /b 0

:missing
echo Install 64-bit MinGW-w64 GCC and binutils, then run this file with their bin folder on PATH.
echo See BUILD.md in this folder for instructions.
exit /b 1

:failed
echo Build failed. Review the compiler output above.
exit /b 1
