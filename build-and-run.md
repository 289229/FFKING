---
description: 在本项目中编译、运行或排查 gcc 找不到、中文乱码、任务挂起等构建问题时参考
alwaysApply: false
enabled: true
---

# 构建与运行指南

## 常用命令

- `build_gui.bat`（交互）或 `build_gui.bat --no-pause`（IDE 任务 / 自动化）：一次编译 GUI 与控制台两个版本。
- `run.bat` 启动 `env_quiz_gui.exe`；`run_console.bat` 启动 `env_quiz_console.exe`。
- `make all` / `make gui` / `make console` / `make clean` 适用于带 gcc 的终端（Git Bash / MSYS2 / MinGW shell）。

## 编译器探测

用户机器 PATH 默认没有 gcc。`build_gui.bat` 按以下顺序自动查找并前置到 PATH：

1. 当前 PATH 中的 `gcc`
2. `%LOCALAPPDATA%\Temp\envquiz_toolchain\mingw\mingw64\bin`（便携 MinGW-W64）
3. `C:\mingw64\bin`
4. `C:\Program Files\mingw-w64\*\mingw64\bin`
5. `C:\Program Files (x86)\Dev-Cpp\MinGW64\bin`

`.codebuddy/settings.local.json` 中的 `ENVQUIZ_MINGW_BIN` 指向便携工具链目录，`.vscode/tasks.json` 会自动将其前置到构建任务 PATH；也可在终端中手动执行 `set PATH=%ENVQUIZ_MINGW_BIN%;%PATH%` 后使用 `gcc` 或 `make`。

## 编译参数说明

- GUI：`gcc -std=c99 -Wall -O2 -municode -mwindows ui_*.c <core> -lcomctl32 -o env_quiz_gui.exe`
  其中 `<core>` 为 `data.c auth.c question.c exam.c score.c wrong.c admin.c`。
- 控制台：`gcc -std=c99 -Wall -O2 main.c <core> -o env_quiz_console.exe`
- `-municode` 提供 `wWinMain`，`-mwindows` 隐藏控制台窗口；缺少任一参数都会导致链接失败。
- `env_quiz_gui.exe.manifest` 提供 Common Controls v6 视觉样式与 DPI 感知，需与 exe 保持同目录。

## IDE 任务注意

- `.vscode/tasks.json` 调用 `build_gui.bat --no-pause`，避免 `pause` 在 IDE 任务面板中挂起。
- 若出现 `env_quiz_gui.exe` 无法覆盖，先关闭正在运行的旧进程再重新编译。
