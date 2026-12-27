/* auth.c —— 选手注册、登录校验与管理员用户管理 */
#include "data.h"
#include "auth.h"
#include <string.h>
#include <ctype.h>

static int IsBlank(const char *s) {
    int i;
    for (i = 0; s[i] != '\0'; ++i) {
        if (!isspace((unsigned char)s[i])) return 0;
    }
    return 1;
}

/* 【报告代码⑥ 注册登录与用户管理】控制台选手注册与登录校验（3 次机会、角色分流） */
int Register(void) {
    User u;
    char buf[128];
    memset(&u, 0, sizeof(u));

    printf("\n----- 选手注册 -----\n");
    while (1) {
        if (!ReadLine("学号/编号：", buf, sizeof(buf))) return 0;
        if (IsBlank(buf) || strlen(buf) >= MAX_ID) {
            printf("学号不能为空且不超过 %d 个字符。\n", MAX_ID - 1);
            continue;
        }
        if (FindUserById(buf) >= 0) {
            printf("该学号已注册，请直接登录或更换学号。\n");
            continue;
        }
        strcpy(u.id, buf);
        break;
    }
    while (1) {
        if (!ReadLine("姓名：", buf, sizeof(buf))) return 0;
        if (IsBlank(buf) || strlen(buf) >= MAX_NAME) {
            printf("姓名不能为空且不超过 %d 个字符。\n", MAX_NAME - 1);
            continue;
        }
        strcpy(u.name, buf);
        break;
    }
    while (1) {
        if (!ReadLine("组别/班级：", buf, sizeof(buf))) return 0;
        if (IsBlank(buf) || strlen(buf) >= MAX_GROUP) {
            printf("组别不能为空且不超过 %d 个字符。\n", MAX_GROUP - 1);
            continue;
        }
        strcpy(u.group, buf);
        break;
    }
    while (1) {
        if (!ReadLine("密码：", buf, sizeof(buf))) return 0;
        if (IsBlank(buf) || strlen(buf) >= MAX_PWD) {
            printf("密码不能为空且不超过 %d 个字符。\n", MAX_PWD - 1);
            continue;
        }
        strcpy(u.password, buf);
        break;
    }
    if (g_userCount >= MAX_USERS) {
        printf("用户数量已达上限，无法注册。\n");
        return 0;
    }
    u.role = ROLE_PLAYER;
    g_users[g_userCount++] = u;
    SaveUsers();
    printf("注册成功！欢迎 %s（%s）。\n", u.name, u.id);
    return 1;
}

int Login(User *out) {
    char id[MAX_ID], pwd[MAX_PWD];
    int tries;
    for (tries = 0; tries < 3; ++tries) {
        int idx;
        printf("\n----- 用户登录（还可尝试 %d 次）-----\n", 3 - tries);
        if (!ReadLine("学号/编号：", id, sizeof(id))) return -1;
        if (!ReadLine("密码：", pwd, sizeof(pwd))) return -1;
        idx = FindUserById(id);
        if (idx >= 0 && strcmp(g_users[idx].password, pwd) == 0) {
            *out = g_users[idx];
            printf("登录成功！%s，身份：%s\n",
                   g_users[idx].name,
                   g_users[idx].role == ROLE_ADMIN ? "管理员" : "选手");
            return g_users[idx].role;
        }
        printf("学号或密码错误！\n");
    }
    printf("连续输错 3 次，返回主菜单。\n");
    return -1;
}

/* ---------- UI 无关的纯逻辑接口 ---------- */

static void SetErr(char *err, int errSize, const char *msg) {
    if (err != NULL && errSize > 0) SafeCopy(err, msg, errSize);
}

/* 【报告代码⑥ 注册登录与用户管理】GUI/控制台共用的登录与注册纯逻辑校验 */
int AuthLogin(const char *id, const char *pwd, User *out) {
    int idx;
    if (id == NULL || pwd == NULL || out == NULL) return -1;
    idx = FindUserById(id);
    if (idx >= 0 && strcmp(g_users[idx].password, pwd) == 0) {
        *out = g_users[idx];
        return g_users[idx].role;
    }
    return -1;
}

int AuthRegister(const char *id, const char *name, const char *group,
                 const char *pwd, char *err, int errSize) {
    User u;
    if (id == NULL || name == NULL || group == NULL || pwd == NULL) {
        SetErr(err, errSize, "输入信息不完整。");
        return 0;
    }
    memset(&u, 0, sizeof(u));
    if (IsBlank(id) || strlen(id) >= MAX_ID) {
        SetErr(err, errSize, "学号/编号不能为空且不超过 31 个字符。");
        return 0;
    }
    if (FindUserById(id) >= 0) {
        SetErr(err, errSize, "该学号已注册，请直接登录或更换学号。");
        return 0;
    }
    if (IsBlank(name) || strlen(name) >= MAX_NAME) {
        SetErr(err, errSize, "姓名不能为空且不超过 31 个字符。");
        return 0;
    }
    if (IsBlank(group) || strlen(group) >= MAX_GROUP) {
        SetErr(err, errSize, "组别/班级不能为空且不超过 31 个字符。");
        return 0;
    }
    if (IsBlank(pwd) || strlen(pwd) >= MAX_PWD) {
        SetErr(err, errSize, "密码不能为空且不超过 31 个字符。");
        return 0;
    }
    if (g_userCount >= MAX_USERS) {
        SetErr(err, errSize, "用户数量已达上限，无法注册。");
        return 0;
    }
    strcpy(u.id, id);
    strcpy(u.name, name);
    strcpy(u.group, group);
    strcpy(u.password, pwd);
    u.role = ROLE_PLAYER;
    g_users[g_userCount++] = u;
    SaveUsers();
    return 1;
}

/* 【报告代码⑥ 注册登录与用户管理】删除选手（同步清错题）、重置密码纯逻辑 */
int AuthDeletePlayer(const char *id, char *err, int errSize) {
    int idx, j, k;
    if (id == NULL) return 0;
    idx = FindUserById(id);
    if (idx < 0 || g_users[idx].role == ROLE_ADMIN) {
        SetErr(err, errSize, "未找到该选手，或不允许删除管理员账号。");
        return 0;
    }
    for (j = idx; j < g_userCount - 1; ++j) g_users[j] = g_users[j + 1];
    g_userCount--;
    for (j = 0, k = 0; j < g_wrongCount; ++j) {
        if (strcmp(g_wrongs[j].id, id) != 0) g_wrongs[k++] = g_wrongs[j];
    }
    g_wrongCount = k;
    SaveUsers();
    SaveWrongs();
    return 1;
}

int AuthResetPassword(const char *id, const char *pwd, char *err, int errSize) {
    int idx;
    if (id == NULL || pwd == NULL) return 0;
    idx = FindUserById(id);
    if (idx < 0) {
        SetErr(err, errSize, "未找到该用户。");
        return 0;
    }
    if (IsBlank(pwd) || strlen(pwd) >= MAX_PWD) {
        SetErr(err, errSize, "密码不能为空且不超过 31 个字符。");
        return 0;
    }
    strcpy(g_users[idx].password, pwd);
    SaveUsers();
    return 1;
}

/* 【报告代码⑥ 注册登录与用户管理】控制台管理员用户管理菜单：查看、删除选手、重置密码 */
void ManageUsers(void) {
    while (1) {
        int i, choice;
        printf("\n----- 用户管理 -----\n");
        printf("当前共 %d 个用户：\n", g_userCount);
        printf("序号 | 学号/编号 | 姓名 | 组别 | 身份\n");
        for (i = 0; i < g_userCount; ++i) {
            printf("%-4d | %s | %s | %s | %s\n", i + 1,
                   g_users[i].id, g_users[i].name, g_users[i].group,
                   g_users[i].role == ROLE_ADMIN ? "管理员" : "选手");
        }
        printf("1. 删除选手   2. 重置密码   0. 返回上级\n");
        choice = ReadIntInRange("请选择：", 0, 2);
        if (choice == 0) break;
        if (choice == 1) {
            char id[MAX_ID];
            int idx, j, k;
            ReadLine("输入要删除的选手学号：", id, sizeof(id));
            idx = FindUserById(id);
            if (idx < 0 || g_users[idx].role == ROLE_ADMIN) {
                printf("未找到该选手，或不允许删除管理员账号。\n");
                continue;
            }
            for (j = idx; j < g_userCount - 1; ++j) g_users[j] = g_users[j + 1];
            g_userCount--;
            /* 同步清理该选手的错题记录 */
            for (j = 0, k = 0; j < g_wrongCount; ++j) {
                if (strcmp(g_wrongs[j].id, id) != 0) g_wrongs[k++] = g_wrongs[j];
            }
            g_wrongCount = k;
            SaveUsers();
            SaveWrongs();
            printf("已删除选手 %s 及其错题记录。\n", id);
        } else if (choice == 2) {
            char id[MAX_ID], pwd[MAX_PWD];
            int idx;
            ReadLine("输入要重置密码的学号：", id, sizeof(id));
            idx = FindUserById(id);
            if (idx < 0) { printf("未找到该用户。\n"); continue; }
            while (1) {
                if (!ReadLine("新密码：", pwd, sizeof(pwd))) break;
                if (IsBlank(pwd) || strlen(pwd) >= MAX_PWD) {
                    printf("密码不能为空且不超过 %d 个字符。\n", MAX_PWD - 1);
                    continue;
                }
                strcpy(g_users[idx].password, pwd);
                SaveUsers();
                printf("密码已重置。\n");
                break;
            }
        }
    }
}
