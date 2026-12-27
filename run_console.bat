@echo off
chcp 65001 >nul
cd /d "%~dp0"
if not exist env_quiz_console.exe call build_gui.bat --no-pause
env_quiz_console.exe
