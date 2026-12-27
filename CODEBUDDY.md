# 环境知识问答竞赛系统（EnvQuiz）

纯 C 语言（C99）+ Win32 API 图形界面版，同时保留控制台版；不依赖第三方库，两个版本共用同一套核心业务模块与 `data/*.dat` 数据文件。

## 目录结构

| 文件 | 职责 |
| --- | --- |
| `main.c` | 控制台版入口与菜单 |
| `data.h` / `data.c` | 全局常量、结构体、链表与数据文件读写 |
| `auth.h` / `auth.c` | 注册、登录、身份管理；`Auth*` 为 UI 无关纯逻辑接口 |
| `question.h` / `question.c` | 题库链表、校验、增删改查；`Question*` 纯逻辑接口 |
| `exam.h` / `exam.c` | 分层组卷、判分、计时设置；`GradeOne` 等纯逻辑接口 |
| `score.h` / `score.c` | 成绩记录、排序、CSV 导出；`Score*` 纯逻辑接口 |
| `wrong.h` / `wrong.c` | 错题本记录与清理；`Wrong*` 纯逻辑接口 |
| `admin.h` / `admin.c` | 管理员控制台菜单 |
| `ui_util.h` / `ui_util.c` | Win32 公共工具、控件构造、布局常量、U8/U8F 转换、视图刷新 |
| `ui_main.c` | 主窗口、导航、消息分发、定时器 |
| `ui_login.c` | 登录 / 选手注册窗口 |
| `ui_exam.c` | 限时答题、逐题反馈、结算 |
| `ui_views.c` | 排行榜、错题回顾、个人成绩、分类题库 |
| `ui_admin.c` | 题库管理、用户管理、历史成绩、系统设置 |
| `data/` | 运行时数据文件（不要提交用户密码或清空） |
| `.vscode/tasks.json` / `launch.json` | CodeBuddy / VS Code 构建与运行任务 |
| `.codebuddy/rules/` | 项目级编码与构建规则 |

## 构建与运行

在本项目根目录执行（CodeBuddy 集成终端同样适用）：

- `build_gui.bat` 或 `build_gui.bat --no-pause`：编译 `env_quiz_gui.exe` 与 `env_quiz_console.exe`；脚本会自动探测 gcc，找不到时给出提示。
- `run.bat`：启动图形界面版；`run_console.bat`：启动控制台版。
- `make gui` / `make console` / `make all` / `make clean`：Makefile 构建（需终端 PATH 中有 gcc）。
- CodeBuddy 任务：`编译 图形界面版 (Win32 GUI)`（默认生成任务）、`编译 控制台版`、`运行 图形界面版`、`运行 控制台版`。

本机 PATH 默认没有 gcc；编译脚本优先使用 PATH 中的 gcc，其次自动探测便携 MinGW：
`%LOCALAPPDATA%\Temp\envquiz_toolchain\mingw\mingw64\bin`、`C:\mingw64\bin`、
`C:\Program Files\mingw-w64\*\mingw64\bin`、`C:\Program Files (x86)\Dev-Cpp\MinGW64\bin`。
`.codebuddy/settings.local.json` 通过 `ENVQUIZ_MINGW_BIN` 指向便携工具链目录，`.vscode/tasks.json` 会自动把它前置到构建任务的 PATH。

## 生成 / 修改代码时必须遵守

1. **编码与字符**：所有 `.c` / `.h` 使用 UTF-8（无 BOM）；Win32 代码一律使用宽字符 API（`*W`），中文字符串用 `U8("...")` / `U8F(...)` 转换，禁止直接把 UTF-8 `char*` 传给 `MessageBoxW`、`SetWindowTextW` 等宽字符函数。
2. **分层**：业务逻辑放在 `data/auth/question/exam/score/wrong` 的 `Auth*` / `Question*` / `Score*` / `Wrong*` 等纯逻辑函数中，不调用 `printf` / `scanf`；`ui_*.c` 只负责 Win32 控件与交互。GUI 版与控制台版必须同时保持可编译。
3. **数据兼容**：`data/*.dat` 为 UTF-8 文本、竖线 `|` 分隔；字段顺序、枚举取值（角色、题型、分类、难度）和 `F_*` 路径不得擅自更改，GUI 版与控制台版必须能互相读写同一份数据。
4. **依赖**：仅使用 C 标准库与 Win32 API（GUI 链接 `-lcomctl32`），不引入第三方库；编译参数保持 `-std=c99 -Wall -O2`，GUI 额外需要 `-municode -mwindows`。
5. **同步构建清单**：新增或删除 `.c` 文件时，必须同步修改 `Makefile`、`build_gui.bat`、`.vscode/tasks.json` 三处源文件列表。
6. **窗口消息**：`ui_main.c` 按 `WM_COMMAND` / `WM_NOTIFY` / `WM_TIMER` 分发给当前视图；新增控件 ID 需在 `ui_util.h` 的 `ID_*_BASE` 分段内分配，避免冲突。
7. **批处理脚本**：`.bat` 文件保持纯 ASCII 内容（提示用英文）并以 `cd /d "%~dp0"` 开头，避免 cmd 代码页乱码和调用目录错误；IDE 调用时传 `--no-pause`。
