/* exam.c —— 分层洗牌组卷、非阻塞限时作答、逐题即时反馈与自动判分 */
#include "data.h"
#include "question.h"
#include "exam.h"
#include "score.h"
#include "wrong.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#endif

#define MAX_Q 2000   /* 【报告代码⑩ 组卷算法测试与调参】候选题库池上限参数 */

/* 【报告代码⑨ 随机组卷、限时答题与判分计分】Fisher-Yates 洗牌与双数组同步洗牌 */
/* Fisher-Yates 洗牌（数据结构教材中的数组洗牌算法） */
static void ShuffleInt(int a[], int n) {
    int i;
    srand((unsigned int)time(NULL));
    for (i = n - 1; i > 0; --i) {
        int j = rand() % (i + 1);
        int t = a[i]; a[i] = a[j]; a[j] = t;
    }
}

/* 把两个数组同步洗牌 */
static void ShufflePair(int a[], int b[], int n) {
    int i;
    srand((unsigned int)time(NULL));
    for (i = n - 1; i > 0; --i) {
        int j = rand() % (i + 1), t;
        t = a[i]; a[i] = a[j]; a[j] = t;
        t = b[i]; b[i] = b[j]; b[j] = t;
    }
}

/* 【报告代码⑨ 随机组卷、限时答题与判分计分】分层抽题桶：洗牌后按类别均衡稳定选择 */
/*
 * 从 (type, difficulty) 桶中抽取 need 道题；type 或 difficulty 为 0 表示不限。
 * 抽取前先洗牌，再按「各类别已抽数量」升序稳定选择排序，使类别尽量均衡。
 */
static int DrawBucket(int type, int difficulty, int need,
                      int paper[], int *pLen, int used[], int catCount[]) {
    int pool[MAX_Q], poolCat[MAX_Q], cnt = 0, take, i, j;
    Question *p;
    if (*pLen >= MAX_PAPER) return 0;

    for (p = g_qHead; p != NULL && cnt < MAX_Q; p = p->next) {
        if ((type == 0 || p->type == type) &&
            (difficulty == 0 || p->difficulty == difficulty) &&
            !used[p->id]) {
            pool[cnt] = p->id;
            poolCat[cnt] = p->category;
            cnt++;
        }
    }
    ShufflePair(pool, poolCat, cnt);

    /* 稳定选择排序：类别已抽数少的候选题优先 */
    for (i = 0; i < cnt; ++i) {
        int best = i;
        for (j = i + 1; j < cnt; ++j) {
            if (catCount[poolCat[j]] < catCount[poolCat[best]]) best = j;
        }
        if (best != i) {
            int t = pool[i]; pool[i] = pool[best]; pool[best] = t;
            t = poolCat[i]; poolCat[i] = poolCat[best]; poolCat[best] = t;
        }
    }

    take = need;
    if (take > cnt) take = cnt;
    if (take > MAX_PAPER - *pLen) take = MAX_PAPER - *pLen;
    for (i = 0; i < take; ++i) {
        paper[(*pLen)++] = pool[i];
        used[pool[i]] = 1;
        catCount[poolCat[i]]++;
    }
    return take;
}

/* 【报告代码⑨ 随机组卷、限时答题与判分计分】分层配额组卷主函数 */
/* 组卷：先按题型与难度配额分层抽取，不足时顺延补齐，最后整体洗牌 */
int MakePaper(int paper[]) {
    int used[MAX_Q] = {0};
    int catCount[CAT_COUNT + 1] = {0};
    /* 【报告代码⑩ 组卷算法测试与调参】题型×难度配额矩阵（调参核心参数） */
    int quota[4][4] = {
        {0, 0, 0, 0},
        {0, 3, 1, 1},   /* 单选：简单3 中等1 困难1 */
        {0, 2, 1, 0},   /* 多选：简单2 中等1 困难0 */
        {0, 1, 1, 0}    /* 判断：简单1 中等1 困难0 */
    };
    int typeNeed[4] = {0, Q_SINGLE, Q_MULTI, Q_JUDGE};
    int gotByType[4] = {0};
    int len = 0, t, d;

    for (t = 1; t <= 3; ++t) {
        for (d = 1; d <= 3; ++d) {
            int got = DrawBucket(t, d, quota[t][d], paper, &len, used, catCount);
            gotByType[t] += got;
        }
    }
    /* 【报告代码⑩ 组卷算法测试与调参】题库不足时的两级顺延补齐策略（可测试不同规模题库） */
    /* 难度桶不足时，在同题型内不限难度补齐 */
    for (t = 1; t <= 3; ++t) {
        int gap = typeNeed[t] - gotByType[t];
        if (gap > 0) gotByType[t] += DrawBucket(t, 0, gap, paper, &len, used, catCount);
    }
    /* 若某题型题库整体不足，从全库补齐，尽量凑满 EXAM_COUNT */
    if (len < EXAM_COUNT) {
        DrawBucket(0, 0, EXAM_COUNT - len, paper, &len, used, catCount);
    }
    ShuffleInt(paper, len);
    return len;
}

/* 【报告代码⑨ 随机组卷、限时答题与判分计分】按题型基础分×难度系数判分：答对加满分、答错扣一半 */
/* 按题型基础分 × 难度系数计算单题分值 */
static double FullScore(const Question *q) {
    double base = (q->type == TYPE_SINGLE) ? 10.0 :
                  (q->type == TYPE_MULTI)  ? 15.0 : 5.0;
    double factor = (q->difficulty == 1) ? 1.0 :
                    (q->difficulty == 2) ? 1.5 : 2.0;
    return base * factor;
}

double GradeOne(const Question *q, const char *ans, int *correct) {
    double full = FullScore(q);
    if (ans == NULL || ans[0] == '\0') { *correct = 0; return 0.0; }
    if (strcmp(ans, q->answer) == 0) { *correct = 1; return full; }
    *correct = 0;
    return -0.5 * full;      /* 答错扣该题满分的一半 */
}

int SaveScoreRecord(const ScoreRecord *s) {
    if (s == NULL || g_scoreCount >= MAX_SCORES) return 0;
    g_scores[g_scoreCount++] = *s;
    SaveScores();
    return 1;
}

#ifdef _WIN32
static void ShowTimer(int remain, const char *ans) {
    printf("\r剩余 %2d 秒 | 已输入：%-8s ", remain, ans);
    fflush(stdout);
}

/* 【报告代码④ 后台菜单与限时设置】控制台每题限时作答：_kbhit 非阻塞轮询，超时自动跳出 */
static int ReadAnswerTimed(int limit, char *ans, int *usedSec) {
    time_t start = time(NULL);
    int len = 0, lastShown = -1;
    ans[0] = '\0';
    while (1) {
        int elapsed = (int)difftime(time(NULL), start);
        int remain = limit - elapsed;
        if (remain <= 0) break;
        if (remain != lastShown) {
            ShowTimer(remain, ans);
            lastShown = remain;
        }
        if (_kbhit()) {
            int ch = _getch();
            if (ch == '\r' || ch == '\n') break;
            else if (ch == 8 && len > 0) {
                len--; ans[len] = '\0';
            } else if (isalpha(ch) && len < 7) {
                char c = (char)toupper(ch);
                if (c == 'T') c = 'A';
                if (c == 'F') c = 'B';
                ans[len++] = c;
                ans[len] = '\0';
            }
            ShowTimer(remain, ans);
        }
        Sleep(10);
    }
    printf("\n");
    *usedSec = (int)difftime(time(NULL), start);
    NormalizeAnswer(ans);
    return (*usedSec >= limit && ans[0] == '\0');   /* 超时且未作答 */
}
#else
/* 非 Windows 平台降级：标准输入按回车提交，按实际用时判定是否超时 */
static int ReadAnswerTimed(int limit, char *ans, int *usedSec) {
    time_t start = time(NULL);
    printf("（本题限时 %d 秒，输入后按回车）请输入答案：", limit);
    fflush(stdout);
    ans[0] = '\0';
    if (fgets(ans, MAX_ANS, stdin) == NULL) ans[0] = '\0';
    TrimNewline(ans);
    NormalizeAnswer(ans);
    *usedSec = (int)difftime(time(NULL), start);
    return (*usedSec >= limit && ans[0] == '\0');
}
#endif

/* 【报告代码⑨ 随机组卷、限时答题与判分计分】控制台完整竞赛流程：组卷、限时作答、判分与结算 */
void StartExam(const User *u) {
    int paper[MAX_PAPER];
    AnswerRecord recs[MAX_PAPER];
    ScoreRecord s;
    int n, i, rightCount = 0, totalUsed = 0;
    double totalScore = 0.0;
    char matchId[32];

    n = MakePaper(paper);
    if (n == 0) {
        printf("题库为空，无法开始竞赛，请先由管理员录入题目。\n");
        return;
    }
    /* 【报告代码⑩ 组卷算法测试与调参】控制台题库不足时的实际组卷题量提示 */
    if (n < EXAM_COUNT) {
        printf("[提示] 题库仅能抽出 %d 题（不足 %d 题），已按实际题量组卷。\n",
               n, EXAM_COUNT);
    }
    memset(recs, 0, sizeof(recs));
    sprintf(matchId, "M%ld", (long)time(NULL));
    printf("\n===== 竞赛开始 =====\n");
    printf("选手：%s（%s）  共 %d 题  每题限时 %d 秒\n",
           u->name, u->id, n, g_timeLimit);
    printf("计分规则：答对加满分，答错扣一半，不答或超时得 0 分；总分下限为 0。\n");

    for (i = 0; i < n; ++i) {
        Question *q = FindQuestionById(paper[i]);
        char ans[MAX_ANS] = "";
        int usedSec = 0, correct = 0, timeout;
        double score;
        if (q == NULL) continue;
        PrintQuestion(q, 0);
        printf("请输入答案（单选 A-D；多选如 ABC；判断 A/B 或 T/F，回车确认）：\n");
        timeout = ReadAnswerTimed(g_timeLimit, ans, &usedSec);   /* 【报告代码④ 后台菜单与限时设置】应用管理员设置的每题限时 */
        if (timeout) ans[0] = '\0';          /* 超时视为不答 */
        score = GradeOne(q, ans, &correct);
        if (correct) rightCount++;
        totalUsed += usedSec;

        recs[i].qid = q->id;
        strcpy(recs[i].userAnswer, ans);
        strcpy(recs[i].rightAnswer, q->answer);
        recs[i].score = score;
        recs[i].usedSec = usedSec;
        recs[i].timeout = timeout;

        if (timeout) {
            printf("[即时反馈] 超时自动跳过，本题 0 分。正确答案：%s\n", q->answer);
        } else if (ans[0] == '\0') {
            printf("[即时反馈] 未作答，本题 0 分。正确答案：%s\n", q->answer);
        } else if (correct) {
            printf("[即时反馈] 回答正确！+%.1f 分，用时 %d 秒\n", score, usedSec);
        } else {
            printf("[即时反馈] 回答错误！%.1f 分，用时 %d 秒。正确答案：%s\n",
                   score, usedSec, q->answer);
        }
        if (correct == 0) {
            AddWrongRecord(u->id, q->id, ans, q->answer, timeout);
        }
    }

    totalScore = 0.0;
    for (i = 0; i < n; ++i) totalScore += recs[i].score;
    if (totalScore < 0.0) totalScore = 0.0;

    memset(&s, 0, sizeof(s));
    strcpy(s.matchId, matchId);
    strcpy(s.id, u->id);
    strcpy(s.name, u->name);
    strcpy(s.group, u->group);
    s.submitTime = time(NULL);
    s.totalScore = totalScore;
    s.rightCount = rightCount;
    s.totalCount = n;
    s.accuracy = (n > 0) ? (rightCount * 100.0 / n) : 0.0;
    s.totalUsedSec = totalUsed;

    if (g_scoreCount < MAX_SCORES) {
        g_scores[g_scoreCount++] = s;
        SaveScores();
    } else {
        printf("[警告] 成绩记录已满，本次成绩未保存。\n");
    }
    SaveWrongs();

    printf("\n===== 本场结算 =====\n");
    printf("比赛编号：%s\n", matchId);
    printf("总分：%.2f  答对：%d/%d  答对率：%.1f%%  总用时：%d 秒\n",
           s.totalScore, s.rightCount, s.totalCount, s.accuracy, s.totalUsedSec);
    printf("本场错题已写入错题本，可在「错题回顾」中查看解析。\n");
    ShowRank(g_scores, g_scoreCount);
}
