@echo off
chcp 65001 >nul
rem ------------------------------------------------------------
rem  LibrarySystem1 launcher
rem  Switches the working directory to this project folder so
rem  that books.txt / users.txt / records.txt can be found.
rem  (Double-clicking x64\Debug\LibrarySystem1.exe directly gives
rem   an empty library, because the exe looks for the txt files
rem   in the *current* directory.)
rem ------------------------------------------------------------
cd /d "%~dp0"

set "EXE=x64\Debug\LibrarySystem1.exe"
if not exist "%EXE%" set "EXE=x64\Release\LibrarySystem1.exe"
if not exist "%EXE%" (
    echo [ERROR] Executable not found.
    echo Please build the solution in Visual Studio first: Ctrl+Shift+B
    echo.
    pause
    exit /b 1
)

"%EXE%"
echo.
pause
