@echo off
chcp 65001 >nul
setlocal
cd /d "%~dp0"

set "NO_PAUSE=0"
if /i "%~1"=="--no-pause" set "NO_PAUSE=1"

call :find_gcc
if errorlevel 1 (
    echo [ERROR] gcc not found. Add MinGW-w64 mingw64\bin to PATH, or install to one of:
    echo   %%LOCALAPPDATA%%\Temp\envquiz_toolchain\mingw\mingw64\bin
    echo   C:\mingw64\bin
    echo   C:\Program Files\mingw-w64\*\mingw64\bin
    if "%NO_PAUSE%"=="0" pause
    exit /b 1
)

set GUI_SRCS=ui_main.c ui_util.c ui_login.c ui_exam.c ui_views.c ui_admin.c
set CORE_SRCS=data.c auth.c question.c exam.c score.c wrong.c admin.c

echo [1/2] Building GUI: env_quiz_gui.exe ...
gcc -std=c99 -g -municode -mwindows -O2 -Wall %GUI_SRCS% %CORE_SRCS% -lcomctl32 -o env_quiz_gui.exe
if errorlevel 1 (
    echo [ERROR] GUI build failed. Check MinGW-w64 with -municode support.
    if "%NO_PAUSE%"=="0" pause
    exit /b 1
)
echo OK: env_quiz_gui.exe

echo [2/2] Building console: env_quiz_console.exe ...
gcc -std=c99 -g -O2 -Wall main.c %CORE_SRCS% -o env_quiz_console.exe
if errorlevel 1 (
    echo [ERROR] Console build failed.
    if "%NO_PAUSE%"=="0" pause
    exit /b 1
)
echo OK: env_quiz_console.exe

echo.
echo Build finished. Run env_quiz_gui.exe to launch the GUI.
if "%NO_PAUSE%"=="0" pause
exit /b 0

:find_gcc
where gcc >nul 2>nul
if not errorlevel 1 exit /b 0
set "CANDIDATES=%ENVQUIZ_MINGW_BIN%;%LOCALAPPDATA%\Temp\envquiz_toolchain\mingw\mingw64\bin;C:\mingw64\bin;C:\Program Files (x86)\Dev-Cpp\MinGW64\bin;C:\Program Files\Dev-Cpp\MinGW64\bin"
for %%D in ("%CANDIDATES:;=" "%") do (
    if exist "%%~D\gcc.exe" (
        set "PATH=%%~D;%PATH%"
        exit /b 0
    )
)
for /d %%D in ("C:\Program Files\mingw-w64\*\mingw64\bin") do (
    if exist "%%~D\gcc.exe" (
        set "PATH=%%~D;%PATH%"
        exit /b 0
    )
)
exit /b 1
