/* main.c —— 环境知识问答竞赛系统主控入口（纯 C 语言） */
#include "data.h"
#include "auth.h"
#include "question.h"
#include "exam.h"
#include "score.h"
#include "wrong.h"
#include "admin.h"
#ifdef _WIN32
#include <windows.h>
#endif

static void PlayerMenu(const User *u) {
    while (1) {
        int choice;
        printf("\n===== 选手端：%s（%s | %s）=====\n",
               u->name, u->id, u->group);
        printf("1. 开始竞赛      2. 查看排行榜\n");
        printf("3. 错题回顾      4. 个人成绩查询\n");
        printf("5. 分类题库\n");
        printf("0. 返回主菜单\n");
        choice = ReadIntInRange("请选择：", 0, 5);
        switch (choice) {
        case 0: return;
        case 1: StartExam(u);             break;
        case 2: ShowRank(g_scores, g_scoreCount); break;
        case 3: ReviewWrong(u->id);       break;
        case 4: ShowScoreByUser(u->id);   break;
        case 5: ShowQuestionsByCategory(); break;
        }
    }
}

/* 【报告代码① 总体架构与接口设计】控制台表现层入口：初始化数据并调度登录/选手/后台菜单 */
int main(void) {
    User current;
#ifdef _WIN32
    /* 源码与输出均为 UTF-8；强制控制台输入/输出代码页为 65001，避免中文乱码 */
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
    if (GetConsoleOutputCP() != CP_UTF8) {
        SetConsoleOutputCP(CP_UTF8);
    }
    fflush(stdout);
#endif
    printf("========================================\n");
    printf("      环境知识问答竞赛系统  V1.0\n");
    printf("      纯 C 语言 + 数据结构课程设计\n");
    printf("========================================\n");

    DataInit();

    while (1) {
        /* 【报告代码⑥ 注册登录与用户管理】主菜单登录/注册入口 */
        int choice = ReadIntInRange("\n1. 登录   2. 选手注册   0. 退出\n请选择：", 0, 2);
        if (choice == 0) break;
        if (choice == 2) {
            Register();
            continue;
        }
        {
            int role = Login(&current);
            /* 【报告代码④ 后台菜单与限时设置】按登录角色分流到管理员后台 */
            if (role == ROLE_PLAYER) PlayerMenu(&current);
            else if (role == ROLE_ADMIN) AdminMenu();
        }
    }

    FreeQuestions();
    printf("\n感谢使用！\n");
    return 0;
}
