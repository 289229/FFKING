/* admin.c —— 管理员后台菜单调度 */
#include "data.h"
#include "admin.h"
#include "auth.h"
#include "question.h"
#include "score.h"

/* 【报告代码④ 后台菜单与限时设置】控制台管理员后台菜单及每题限时设置（case 5） */
void AdminMenu(void) {
    while (1) {
        int choice;
        printf("\n===== 管理员后台 =====\n");
        printf("1. 题库管理      2. 用户管理\n");
        printf("3. 历史成绩与排行  4. 导出成绩 CSV\n");
        printf("5. 设置每题限时（当前 %d 秒）\n", g_timeLimit);
        printf("0. 返回主菜单\n");
        choice = ReadIntInRange("请选择：", 0, 5);
        switch (choice) {
        case 0: return;
        case 1: QuestionMenu();  break;
        case 2: ManageUsers();   break;
        case 3: ShowHistory();   break;
        case 4: ExportCSV();     break;
        case 5:
            g_timeLimit = ReadIntInRange("请输入每题限时秒数（10~120）：", 10, 120);
            printf("已设置每题限时为 %d 秒（下次答题生效）。\n", g_timeLimit);
            break;
        }
    }
}
