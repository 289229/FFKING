/* wrong.c —— 错题追加、去重、回顾与解析复盘 */
#include "data.h"
#include "question.h"
#include "wrong.h"
#include <string.h>

/* 【报告代码⑧ 错题复盘】错题追加与按「选手+题号」去重更新 */
void AddWrongRecord(const char *id, int qid, const char *userAnswer,
                    const char *rightAnswer, int timeout) {
    int i;
    for (i = 0; i < g_wrongCount; ++i) {
        if (strcmp(g_wrongs[i].id, id) == 0 && g_wrongs[i].qid == qid) {
            /* 同一选手同一题重复做错时更新最近一次作答 */
            strncpy(g_wrongs[i].userAnswer, userAnswer, MAX_ANS - 1);
            strncpy(g_wrongs[i].rightAnswer, rightAnswer, MAX_ANS - 1);
            g_wrongs[i].timeout = timeout;
            return;
        }
    }
    if (g_wrongCount >= MAX_WRONGS) return;
    memset(&g_wrongs[g_wrongCount], 0, sizeof(WrongRecord));
    strncpy(g_wrongs[g_wrongCount].id, id, MAX_ID - 1);
    g_wrongs[g_wrongCount].qid = qid;
    strncpy(g_wrongs[g_wrongCount].userAnswer, userAnswer, MAX_ANS - 1);
    strncpy(g_wrongs[g_wrongCount].rightAnswer, rightAnswer, MAX_ANS - 1);
    g_wrongs[g_wrongCount].timeout = timeout;
    g_wrongCount++;
}

/* 【报告代码⑧ 错题复盘】按选手清空错题本并持久化 */
int ClearWrongsByUser(const char *id) {
    int i, k = 0, removed;
    if (id == NULL) return 0;
    for (i = 0; i < g_wrongCount; ++i) {
        if (strcmp(g_wrongs[i].id, id) != 0) g_wrongs[k++] = g_wrongs[i];
    }
    removed = g_wrongCount - k;
    g_wrongCount = k;
    SaveWrongs();
    return removed;
}

static void ClearWrongByUser(const char *id) {
    ClearWrongsByUser(id);
    printf("已清空该选手的错题本。\n");
}

/* 【报告代码⑧ 错题复盘】控制台错题逐题回顾、题干解析展示与清空 */
void ReviewWrong(const char *id) {
    int i, cnt = 0, choice;
    printf("\n===== 错题回顾与结果复盘 =====\n");
    for (i = 0; i < g_wrongCount; ++i) {
        WrongRecord *w = &g_wrongs[i];
        Question *q;
        if (strcmp(w->id, id) != 0) continue;
        cnt++;
        q = FindQuestionById(w->qid);
        printf("\n--- 错题 %d ---\n", cnt);
        if (q != NULL) {
            PrintQuestion(q, 1);
            printf("  你的答案：%s%s\n",
                   w->userAnswer[0] ? w->userAnswer : "（未作答）",
                   w->timeout ? "（超时自动跳过）" : "（答错）");
        } else {
            printf("题号 %d：%s | 正确答案：%s\n",
                   w->qid, w->userAnswer[0] ? w->userAnswer : "（未作答）",
                   w->rightAnswer);
            printf("  解析：该题已从题库中移除，暂无解析。\n");
        }
    }
    if (cnt == 0) {
        printf("当前没有错题记录，继续保持！\n");
        return;
    }
    printf("\n共 %d 道错题。\n", cnt);
    choice = ReadIntInRange("是否清空本人错题本？（1 清空 / 0 返回）：", 0, 1);
    if (choice == 1) ClearWrongByUser(id);
}
