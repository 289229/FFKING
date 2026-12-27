---
description: 环境知识问答竞赛系统的 C99 / Win32 编码规范，生成或修改源码时始终加载
alwaysApply: true
enabled: true
---

# C99 / Win32 编码规范

- 源码统一 UTF-8（无 BOM）、4 空格缩进、C99 语法；不使用 C++ 特性或第三方库。
- Win32 界面代码只用宽字符 API（`CreateWindowExW`、`SetWindowTextW`、`MessageBoxW` 等），字符串常量通过 `U8("...")` / `U8F(...)` 转换；`ui_util.c` 中的 `U8()` 使用轮转缓冲区，不要在一条语句里同时依赖多个 `U8()` 的返回值长期存活。
- 业务逻辑与界面分离：可复用逻辑写到 `auth.c` / `question.c` / `exam.c` / `score.c` / `wrong.c` 的 UI 无关接口中，控制台版保留原有函数入口，GUI 版调用纯逻辑接口。
- 所有全局数组使用 `data.h` 中的 `MAX_*` 上限，字符串写入使用 `snprintf` / 带长度限制的拷贝，避免溢出。
- 新增 `.c` 文件时同步更新 `Makefile`、`build_gui.bat`、`.vscode/tasks.json` 的源文件列表。
- `.bat` 脚本必须保持**纯 ASCII 内容**（提示信息用英文），并在开头 `cd /d "%~dp0"`；Windows cmd 按系统代码页解析批处理，UTF-8 中文会在 CodeBuddy 终端下乱码并被拆成错误命令。

## 数据格式红线

- `data/` 下文件为 UTF-8 文本，竖线 `|` 分隔；保留 `users.dat`、`questions.dat`、`scores.dat`、`wrongbook.dat` 的字段顺序与枚举含义。
- 不允许在代码中重置、覆盖或清空 `data/` 内已有用户数据；测试涉及写操作时先备份再还原。
- 导出 CSV 保留 UTF-8 BOM 以便 Excel 正确识别中文。
