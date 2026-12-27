/* question.c —— 题库单链表录入、修改、删除、查询与统计 */
#include "data.h"
#include "question.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* 【报告代码③ 题库维护与答案规范化】答案规范化：转大写、去空格、T/F 映射 A/B、排序去重 */
void NormalizeAnswer(char *ans) {
    int i, n = 0;
    char tmp[MAX_ANS];
    for (i = 0; ans[i] != '\0' && n < MAX_ANS - 1; ++i) {
        char c = (char)toupper((unsigned char)ans[i]);
        if (c == ' ' || c == '\t') continue;
        if (c == 'T') c = 'A';
        if (c == 'F') c = 'B';
        tmp[n++] = c;
    }
    tmp[n] = '\0';
    strcpy(ans, tmp);
    SortAnswerChars(ans);
}

int ValidAnswer(int type, char *ans) {
    int i, len;
    NormalizeAnswer(ans);
    len = (int)strlen(ans);
    if (type == TYPE_SINGLE) {
        return len == 1 && ans[0] >= 'A' && ans[0] <= 'D';
    }
    if (type == TYPE_JUDGE) {
        return len == 1 && (ans[0] == 'A' || ans[0] == 'B');
    }
    if (type == TYPE_MULTI) {
        if (len < 2 || len > 4) return 0;
        for (i = 0; i < len; ++i) {
            if (ans[i] < 'A' || ans[i] > 'D') return 0;
        }
        return 1;
    }
    return 0;
}

void PrintQuestion(const Question *q, int showAnswer) {
    int i;
    if (q == NULL) return;
    printf("\n[第 %d 题] %s | 类别：%s | 难度：%s",
           q->id, TypeName(q->type), CategoryName(q->category),
           DifficultyName(q->difficulty));
    if (showAnswer) printf(" | 满分：%.1f 分",
         (q->type == TYPE_SINGLE ? 10.0 : (q->type == TYPE_MULTI ? 15.0 : 5.0))
         * (q->difficulty == 1 ? 1.0 : (q->difficulty == 2 ? 1.5 : 2.0)));
    printf("\n%s\n", q->stem);
    for (i = 0; i < 4; ++i) {
        if (q->opt[i][0] != '\0') printf("  %s\n", q->opt[i]);
    }
    if (q->type == TYPE_JUDGE) printf("  （输入 A 或 T 表示正确，B 或 F 表示错误）\n");
    if (showAnswer) {
        printf("  正确答案：%s\n", q->answer);
        printf("  解析：%s\n", q->explain);
    }
}

/* 【报告代码③ 题库维护与答案规范化】控制台录入/修改题目字段，答案经 ValidAnswer 规范化校验 */
/* 录入或重新填写一道题的全部字段；modify=1 时允许回车保留原值 */
static int InputQuestionFields(Question *q, int modify) {
    char buf[512];
    int i;

    printf("题型（1 单选 2 多选 3 判断）：");
    if (modify) printf("[当前 %s，回车保留] ", TypeName(q->type));
    if (!ReadLine("", buf, sizeof(buf))) return 0;
    if (buf[0] != '\0' || !modify) {
        int t = atoi(buf);
        if (t < TYPE_SINGLE || t > TYPE_JUDGE) { printf("题型无效。\n"); return 0; }
        q->type = t;
    }

    printf("类别（1 水 2 大气 3 土壤 4 生态 5 垃圾分类 6 碳中和）：");
    if (modify) printf("[当前 %s，回车保留] ", CategoryName(q->category));
    if (!ReadLine("", buf, sizeof(buf))) return 0;
    if (buf[0] != '\0' || !modify) {
        int c = atoi(buf);
        if (c < 1 || c > CAT_COUNT) { printf("类别无效。\n"); return 0; }
        q->category = c;
    }

    printf("难度（1 简单 2 中等 3 困难）：");
    if (modify) printf("[当前 %s，回车保留] ", DifficultyName(q->difficulty));
    if (!ReadLine("", buf, sizeof(buf))) return 0;
    if (buf[0] != '\0' || !modify) {
        int d = atoi(buf);
        if (d < 1 || d > 3) { printf("难度无效。\n"); return 0; }
        q->difficulty = d;
    }

    printf("题干：");
    if (modify) printf("[回车保留] ");
    if (!ReadLine("", buf, sizeof(buf))) return 0;
    if (buf[0] != '\0' || !modify) {
        if (strlen(buf) == 0 || strlen(buf) >= MAX_STEM) { printf("题干不能为空或过长。\n"); return 0; }
        strcpy(q->stem, buf);
    }

    for (i = 0; i < 4; ++i) {
        char label[16];
        sprintf(label, "选项 %c：", 'A' + i);
        if (q->type == TYPE_JUDGE && i >= 2) { strcpy(q->opt[i], ""); continue; }
        if (q->type == TYPE_JUDGE) {
            strcpy(q->opt[0], "A. 正确");
            strcpy(q->opt[1], "B. 错误");
            continue;
        }
        printf("%s", label);
        if (modify) printf("[回车保留] ");
        if (!ReadLine("", buf, sizeof(buf))) return 0;
        if (buf[0] != '\0' || !modify) {
            if (strlen(buf) >= MAX_OPT) { printf("选项过长。\n"); return 0; }
            strcpy(q->opt[i], buf);
        }
    }

    while (1) {
        printf("标准答案（单选 A-D；多选如 ABC；判断 A/B 或 T/F）：");
        if (modify) printf("[当前 %s，回车保留] ", q->answer);
        if (!ReadLine("", buf, sizeof(buf))) return 0;
        if (buf[0] == '\0' && modify) break;
        if (ValidAnswer(q->type, buf)) {
            strcpy(q->answer, buf);
            break;
        }
        printf("答案格式与题型不符，请重新输入。\n");
    }

    printf("答案解析：");
    if (modify) printf("[回车保留] ");
    if (!ReadLine("", buf, sizeof(buf))) return 0;
    if (buf[0] != '\0' || !modify) {
        if (strlen(buf) >= MAX_EXPLAIN) { printf("解析过长。\n"); return 0; }
        strcpy(q->explain, buf);
    }
    return 1;
}

/* 【报告代码③ 题库维护与答案规范化】控制台题库维护：录入、修改、删除、查询、统计并保存 questions.dat */
static void AddQuestion(void) {
    Question *q = (Question *)calloc(1, sizeof(Question));
    if (q == NULL) { printf("内存分配失败。\n"); return; }
    q->id = NextQuestionId();
    printf("\n----- 录入新题（题号自动分配为 %d）-----\n", q->id);
    if (!InputQuestionFields(q, 0)) {
        free(q);
        printf("录入已取消。\n");
        return;
    }
    InsertQuestionSorted(q);
    SaveQuestions();
    printf("录入成功！当前题库共 %d 题。\n", CountQuestionsBy(0, 0, 0));
}

static void ModifyQuestion(void) {
    int id;
    Question *q;
    char buf[64];
    printf("输入要修改的题号（0 取消）：");
    if (!ReadLine("", buf, sizeof(buf))) return;
    id = atoi(buf);
    if (id == 0) return;
    q = FindQuestionById(id);
    if (q == NULL) { printf("未找到题号 %d。\n", id); return; }
    PrintQuestion(q, 1);
    printf("\n----- 修改题号 %d（直接回车表示保留原内容）-----\n", id);
    if (InputQuestionFields(q, 1)) {
        SaveQuestions();
        printf("修改成功并已保存。\n");
    } else {
        printf("修改未完成。\n");
    }
}

static void DeleteQuestion(void) {
    int id;
    Question *pre = NULL, *cur = g_qHead;
    printf("输入要删除的题号（0 取消）：");
    id = ReadIntInRange("", 0, 1000000);
    if (id == 0) return;
    while (cur != NULL && cur->id != id) { pre = cur; cur = cur->next; }
    if (cur == NULL) { printf("未找到题号 %d。\n", id); return; }
    if (pre == NULL) g_qHead = cur->next;
    else pre->next = cur->next;
    free(cur);
    SaveQuestions();
    printf("已删除题号 %d，当前题库共 %d 题。\n", id, CountQuestionsBy(0, 0, 0));
}

static void QueryQuestions(void) {
    int type, cat, diff, count = 0;
    Question *p;
    printf("\n----- 题库查询（输入 0 表示不限）-----\n");
    type = ReadIntInRange("题型 1单选 2多选 3判断：", 0, 3);
    cat  = ReadIntInRange("类别 1~6：", 0, CAT_COUNT);
    diff = ReadIntInRange("难度 1简单 2中等 3困难：", 0, 3);
    for (p = g_qHead; p != NULL; p = p->next) {
        if ((type == 0 || p->type == type) &&
            (cat == 0 || p->category == cat) &&
            (diff == 0 || p->difficulty == diff)) {
            PrintQuestion(p, 1);
            count++;
        }
    }
    printf("\n符合条件的题目共 %d 道。\n", count);
}

static void QuestionStats(void) {
    int c, d;
    printf("\n----- 题库题量统计（共 %d 题）-----\n", CountQuestionsBy(0, 0, 0));
    printf("%-10s %-8s %-8s %-8s %-8s\n", "类别", "单选", "多选", "判断", "合计");
    for (c = 1; c <= CAT_COUNT; ++c) {
        int s = CountQuestionsBy(TYPE_SINGLE, c, 0);
        int m = CountQuestionsBy(TYPE_MULTI, c, 0);
        int j = CountQuestionsBy(TYPE_JUDGE, c, 0);
        printf("%-10s %-8d %-8d %-8d %-8d\n", CategoryName(c), s, m, j, s + m + j);
    }
    printf("\n难度分布：\n");
    for (d = 1; d <= 3; ++d) {
        printf("  %s：%d 题\n", DifficultyName(d), CountQuestionsBy(0, 0, d));
    }
    /* 【报告代码⑩ 组卷算法测试与调参】组卷最低题量需求与顺延补齐提示 */
    printf("\n组卷最低需求：单选 %d、多选 %d、判断 %d（共 %d 题）\n",
           Q_SINGLE, Q_MULTI, Q_JUDGE, EXAM_COUNT);
    printf("提示：某类题目不足时，组卷程序会自动从其他类别或难度顺延补齐。\n");
}

/* ---------- UI 无关的纯逻辑接口 ---------- */

static void QSetErr(char *err, int errSize, const char *msg) {
    if (err != NULL && errSize > 0) SafeCopy(err, msg, errSize);
}

double QuestionFullScore(const Question *q) {
    double base, factor;
    if (q == NULL) return 0.0;
    base = (q->type == TYPE_SINGLE) ? 10.0 :
           (q->type == TYPE_MULTI)  ? 15.0 : 5.0;
    factor = (q->difficulty == 1) ? 1.0 :
             (q->difficulty == 2) ? 1.5 : 2.0;
    return base * factor;
}

/* 【报告代码③ 题库维护与答案规范化】GUI/控制台共用的题库维护纯逻辑：字段校验、增删改并持久化 */
/* 校验并填充一道题的全部字段，返回 1 成功 / 0 失败 */
static int FillQuestionFields(Question *q, int type, int category, int difficulty,
                              const char *stem, const char *opt[4],
                              const char *answer, const char *explain,
                              char *err, int errSize) {
    char ans[MAX_ANS];
    int i;
    if (type < TYPE_SINGLE || type > TYPE_JUDGE) {
        QSetErr(err, errSize, "题型无效。"); return 0;
    }
    if (category < 1 || category > CAT_COUNT) {
        QSetErr(err, errSize, "类别无效。"); return 0;
    }
    if (difficulty < 1 || difficulty > 3) {
        QSetErr(err, errSize, "难度无效。"); return 0;
    }
    if (stem == NULL || stem[0] == '\0' || strlen(stem) >= MAX_STEM) {
        QSetErr(err, errSize, "题干不能为空且不超过 511 个字符。"); return 0;
    }
    if (answer == NULL || explain == NULL) {
        QSetErr(err, errSize, "答案或解析缺失。"); return 0;
    }
    if (strlen(explain) >= MAX_EXPLAIN) {
        QSetErr(err, errSize, "解析过长（不超过 511 个字符）。"); return 0;
    }
    SafeCopy(ans, answer, sizeof(ans));
    if (!ValidAnswer(type, ans)) {
        QSetErr(err, errSize, "答案格式与题型不符（单选 A-D；多选如 ABC；判断 A/B 或 T/F）。");
        return 0;
    }
    q->type = type;
    q->category = category;
    q->difficulty = difficulty;
    SafeCopy(q->stem, stem, MAX_STEM);
    strcpy(q->answer, ans);
    SafeCopy(q->explain, explain, MAX_EXPLAIN);
    if (type == TYPE_JUDGE) {
        strcpy(q->opt[0], "A. 正确");
        strcpy(q->opt[1], "B. 错误");
        strcpy(q->opt[2], "");
        strcpy(q->opt[3], "");
    } else {
        for (i = 0; i < 4; ++i) {
            if (opt[i] == NULL || opt[i][0] == '\0' || strlen(opt[i]) >= MAX_OPT) {
                QSetErr(err, errSize, "请填写 A~D 四个选项，且每项不超过 199 个字符。");
                return 0;
            }
            SafeCopy(q->opt[i], opt[i], MAX_OPT);
        }
    }
    return 1;
}

int QuestionAdd(int type, int category, int difficulty, const char *stem,
                const char *opt0, const char *opt1, const char *opt2, const char *opt3,
                const char *answer, const char *explain, char *err, int errSize) {
    const char *opt[4] = {opt0, opt1, opt2, opt3};
    Question *q = (Question *)calloc(1, sizeof(Question));
    if (q == NULL) {
        QSetErr(err, errSize, "内存分配失败。");
        return -1;
    }
    if (!FillQuestionFields(q, type, category, difficulty, stem, opt, answer, explain, err, errSize)) {
        free(q);
        return -1;
    }
    q->id = NextQuestionId();
    InsertQuestionSorted(q);
    SaveQuestions();
    return q->id;
}

int QuestionModify(int id, int type, int category, int difficulty, const char *stem,
                   const char *opt0, const char *opt1, const char *opt2, const char *opt3,
                   const char *answer, const char *explain, char *err, int errSize) {
    const char *opt[4] = {opt0, opt1, opt2, opt3};
    Question *q = FindQuestionById(id);
    Question tmp;
    if (q == NULL) {
        QSetErr(err, errSize, "未找到该题目。");
        return 0;
    }
    memset(&tmp, 0, sizeof(tmp));
    if (!FillQuestionFields(&tmp, type, category, difficulty, stem, opt, answer, explain, err, errSize)) {
        return 0;
    }
    tmp.id = q->id;
    tmp.next = q->next;
    *q = tmp;
    SaveQuestions();
    return 1;
}

int QuestionDelete(int id, char *err, int errSize) {
    Question *pre = NULL, *cur = g_qHead;
    while (cur != NULL && cur->id != id) { pre = cur; cur = cur->next; }
    if (cur == NULL) {
        QSetErr(err, errSize, "未找到该题目。");
        return 0;
    }
    if (pre == NULL) g_qHead = cur->next;
    else pre->next = cur->next;
    free(cur);
    SaveQuestions();
    return 1;
}

/* 按六大环境类别分类查看题库，选择 0 时按类别分组显示全部题目 */
void ShowQuestionsByCategory(void) {
    int choice, c, total = 0;
    Question *p;
    printf("\n===== 分类题库 =====\n");
    for (c = 1; c <= CAT_COUNT; ++c) {
        printf("%d. %s（%d 题）\n", c, CategoryName(c), CountQuestionsBy(0, c, 0));
    }
    printf("0. 全部类别（按分类分组查看）\n");
    choice = ReadIntInRange("请选择类别：", 0, CAT_COUNT);
    for (c = choice > 0 ? choice : 1; c <= (choice > 0 ? choice : CAT_COUNT); ++c) {
        printf("\n--- %s（%d 题）---\n", CategoryName(c), CountQuestionsBy(0, c, 0));
        for (p = g_qHead; p != NULL; p = p->next) {
            if (p->category == c) {
                PrintQuestion(p, 1);
                total++;
            }
        }
    }
    printf("\n共显示 %d 道题目。\n", total);
}

/* 【报告代码③ 题库维护与答案规范化】控制台题库管理子菜单 */
void QuestionMenu(void) {
    while (1) {
        int choice;
        printf("\n===== 题库管理 =====\n");
        printf("1. 录入题目   2. 修改题目   3. 删除题目\n");
        printf("4. 查询题目   5. 题量统计   0. 返回上级\n");
        choice = ReadIntInRange("请选择：", 0, 5);
        if (choice == 0) break;
        switch (choice) {
        case 1: AddQuestion();     break;
        case 2: ModifyQuestion();  break;
        case 3: DeleteQuestion();  break;
        case 4: QueryQuestions();  break;
        case 5: QuestionStats();   break;
        }
    }
}
