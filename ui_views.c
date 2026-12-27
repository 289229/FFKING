/* ui_views.c —— 排行榜、错题回顾与个人成绩视图（纯 C） */
#include "ui_util.h"
#include "score.h"
#include "wrong.h"
#include "question.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ---------- 排行榜 ---------- */
/* 【报告代码⑦ 排行榜统计】GUI 实时排行榜：排序、名次列表与平均总分/答对率/用时统计 */
#define R_TITLE   (ID_RANK_BASE + 1)
#define R_LIST    (ID_RANK_BASE + 2)
#define R_SUMMARY (ID_RANK_BASE + 3)
#define R_REFRESH (ID_RANK_BASE + 4)
#define R_TIP     (ID_RANK_BASE + 5)

static HWND g_rankPanel = NULL;
static ScoreRecord g_sortedScores[MAX_SCORES];

void UIInitRankPanel(HWND panel) {
    const char *headers[] = {"名次", "学号", "姓名", "组别", "总分", "答对率", "总用时", "提交时间"};
    const int widths[]    = {68, 120, 120, 130, 100, 100, 100, 146};
    g_rankPanel = panel;
    UIMakeLabel(panel, R_TITLE, "实时排行榜", 32, 20, 400, 36, 0);
    SendMessageW(GetDlgItem(panel, R_TITLE), WM_SETFONT, (WPARAM)g_ui.hFontTitle, TRUE);
    UIMakeButton(panel, R_REFRESH, "刷新", 812, 22, 104, 36, 0);
    UIMakeListView(panel, R_LIST, 32, 68, 884, 420, headers, widths, 8);
    UIMakeLabel(panel, R_SUMMARY, "", 32, 506, 884, 34, 0);
    UIMakeLabel(panel, R_TIP, "排名规则：总分降序 → 总用时升序 → 学号升序；同分同用时并列按学号先后排列。",
                32, 552, 884, 30, 0);
    SendMessageW(GetDlgItem(panel, R_TIP), WM_SETFONT, (WPARAM)g_ui.hFontSmall, TRUE);
}

void UIRefreshRankView(void) {
    HWND lv = GetDlgItem(g_rankPanel, R_LIST);
    int n = SortScores(g_scores, g_scoreCount, g_sortedScores);
    int i;
    double sumScore = 0, sumAcc = 0, sumTime = 0;
    char buf[512];
    UIClearListView(lv);
    for (i = 0; i < n; ++i) {
        char timeBuf[32] = "未知时间";
        struct tm *tmInfo = localtime(&g_sortedScores[i].submitTime);
        if (tmInfo) strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M", tmInfo);
        {
            const char *cols[8];
            char c0[16], c4[24], c5[24], c6[24];
            sprintf(c0, "%d", i + 1);
            sprintf(c4, "%.2f", g_sortedScores[i].totalScore);
            sprintf(c5, "%.1f%%", g_sortedScores[i].accuracy);
            sprintf(c6, "%ds", g_sortedScores[i].totalUsedSec);
            cols[0] = c0;
            cols[1] = g_sortedScores[i].id;
            cols[2] = g_sortedScores[i].name;
            cols[3] = g_sortedScores[i].group;
            cols[4] = c4;
            cols[5] = c5;
            cols[6] = c6;
            cols[7] = timeBuf;
            UIAddListViewRow(lv, i, cols, 8);
        }
        sumScore += g_sortedScores[i].totalScore;
        sumAcc   += g_sortedScores[i].accuracy;
        sumTime  += g_sortedScores[i].totalUsedSec;
    }
    if (n == 0) {
        UISetText(GetDlgItem(g_rankPanel, R_SUMMARY), "暂无成绩记录，快去「开始竞赛」争夺第一名吧！");
    } else {
        sprintf(buf, "共 %d 条成绩   |   平均总分：%.2f   |   平均答对率：%.1f%%   |   平均用时：%.1f 秒",
                n, sumScore / n, sumAcc / n, sumTime / n);
        UISetText(GetDlgItem(g_rankPanel, R_SUMMARY), buf);
    }
}

int UIHandleRankMsg(HWND panel, UINT msg, WPARAM wp, LPARAM lp) {
    (void)panel; (void)lp;
    if (msg == WM_COMMAND && LOWORD(wp) == R_REFRESH) {
        UIRefreshRankView();
        UISetStatus("排行榜已刷新。");
        return 1;
    }
    return 0;
}

/* ---------- 错题回顾 ---------- */
/* 【报告代码⑧ 错题复盘】GUI 错题回顾：详情解析、列表刷新与清空消息处理 */
#define W_TITLE   (ID_WRONG_BASE + 1)
#define W_LIST    (ID_WRONG_BASE + 2)
#define W_DETAIL  (ID_WRONG_BASE + 3)
#define W_CLEAR   (ID_WRONG_BASE + 4)
#define W_REFRESH (ID_WRONG_BASE + 5)

static HWND g_wrongPanel = NULL;
static int  g_wrongIdx[MAX_WRONGS];
static int  g_wrongShown = 0;

/* 【报告代码⑧ 错题复盘】展示选中错题的题干、选项、个人答案、正确答案与解析 */
static void ShowWrongDetail(int row) {
    HWND detail = GetDlgItem(g_wrongPanel, W_DETAIL);
    if (row < 0 || row >= g_wrongShown) {
        UISetText(detail, "");
        return;
    }
    {
        WrongRecord *w = &g_wrongs[g_wrongIdx[row]];
        Question *q = FindQuestionById(w->qid);
        char buf[2048];
        int len = 0, i;
        if (q == NULL) {
            sprintf(buf, "题号 %d\n你的答案：%s%s\n正确答案：%s\n\n该题已从题库中移除，暂无题干与解析。",
                    w->qid, w->userAnswer[0] ? w->userAnswer : "（未作答）",
                    w->timeout ? "（超时自动跳过）" : "（答错）", w->rightAnswer);
            UISetText(detail, buf);
            return;
        }
        len += sprintf(buf + len, "[第 %d 题] %s | 类别：%s | 难度：%s | 满分：%.1f 分\n",
                       q->id, TypeName(q->type), CategoryName(q->category),
                       DifficultyName(q->difficulty), QuestionFullScore(q));
        len += sprintf(buf + len, "\n%s\n", q->stem);
        for (i = 0; i < 4; ++i) {
            if (q->opt[i][0]) len += sprintf(buf + len, "  %s\n", q->opt[i]);
        }
        len += sprintf(buf + len, "\n你的答案：%s%s\n正确答案：%s\n\n【解析】%s",
                       w->userAnswer[0] ? w->userAnswer : "（未作答）",
                       w->timeout ? "（超时自动跳过）" : "（答错）",
                       q->answer, q->explain);
        UISetText(detail, buf);
    }
}

void UIRefreshWrongView(void) {
    HWND lv = GetDlgItem(g_wrongPanel, W_LIST);
    int i;
    UIClearListView(lv);
    g_wrongShown = 0;
    for (i = 0; i < g_wrongCount; ++i) {
        WrongRecord *w = &g_wrongs[i];
        const char *cols[8];
        Question *q;
        char c0[16], c1[16], c4[24], c5[24], c6[24], stem[80];
        if (strcmp(w->id, g_ui.currentUser.id) != 0) continue;
        if (g_wrongShown >= MAX_WRONGS) break;
        g_wrongIdx[g_wrongShown] = i;
        q = FindQuestionById(w->qid);
        sprintf(c0, "%d", g_wrongShown + 1);
        sprintf(c1, "%d", w->qid);
        sprintf(c4, "%s", w->userAnswer[0] ? w->userAnswer : "未作答");
        sprintf(c5, "%s", w->rightAnswer[0] ? w->rightAnswer : "-");
        sprintf(c6, "%s", w->timeout ? "超时自动跳过" : "答错");
        if (q != NULL) {
            SafeCopy(stem, q->stem, sizeof(stem) - 3);
            if (strlen(q->stem) > sizeof(stem) - 3) strcat(stem, "...");
            cols[2] = TypeName(q->type);
            cols[3] = CategoryName(q->category);
        } else {
            SafeCopy(stem, "（题目已移除）", sizeof(stem));
            cols[2] = "未知";
            cols[3] = "未知";
        }
        cols[0] = c0; cols[1] = c1; cols[4] = c4; cols[5] = c5; cols[6] = c6;
        cols[7] = stem;
        UIAddListViewRow(lv, g_wrongShown, cols, 8);
        g_wrongShown++;
    }
    if (g_wrongShown > 0) {
        ListView_SetItemState(lv, 0, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        ShowWrongDetail(0);
        UISetStatus(U8F("当前共有 %d 道错题，点击列表可查看详细解析。", g_wrongShown));
    } else {
        ShowWrongDetail(-1);
        UISetText(GetDlgItem(g_wrongPanel, W_DETAIL),
                  U8F("当前账号 %s（%s）没有错题记录，继续保持！",
                      g_ui.currentUser.id, g_ui.currentUser.name));
        UISetStatus("当前没有错题记录。");
    }
}

void UIInitWrongPanel(HWND panel) {
    const char *headers[] = {"序号", "题号", "题型", "类别", "你的答案", "正确答案", "状态", "题干摘要"};
    const int widths[]    = {60, 70, 80, 100, 100, 100, 140, 234};
    g_wrongPanel = panel;
    UIMakeLabel(panel, W_TITLE, "错题回顾与解析复盘", 32, 20, 500, 36, 0);
    SendMessageW(GetDlgItem(panel, W_TITLE), WM_SETFONT, (WPARAM)g_ui.hFontTitle, TRUE);
    UIMakeListView(panel, W_LIST, 32, 68, 884, 216, headers, widths, 8);
    UIMakeEdit(panel, W_DETAIL, "", 32, 300, 884, 248,
               ES_MULTILINE | ES_READONLY | ES_WANTRETURN | ES_AUTOVSCROLL);
    UIMakeButton(panel, W_CLEAR, "清空错题本", 668, 566, 128, 38, 0);
    UIMakeButton(panel, W_REFRESH, "刷新", 812, 566, 104, 38, 0);
}

int UIHandleWrongMsg(HWND panel, UINT msg, WPARAM wp, LPARAM lp) {
    (void)panel;
    if (msg == WM_NOTIFY) {
        NMHDR *nm = (NMHDR *)lp;
        if (nm->code == LVN_ITEMCHANGED && nm->idFrom == W_LIST) {
            NMLISTVIEW *nmlv = (NMLISTVIEW *)lp;
            if (nmlv->uNewState & LVIS_SELECTED) ShowWrongDetail(nmlv->iItem);
        }
    }
    if (msg == WM_COMMAND) {
        int id = LOWORD(wp);
        if (id == W_REFRESH) { UIRefreshWrongView(); return 1; }
        if (id == W_CLEAR) {
            if (g_wrongShown == 0) {
                UIMsgBox(panel, "错题本已经是空的。", "提示", MB_OK | MB_ICONINFORMATION);
                return 1;
            }
            if (MessageBoxW(panel, U8("确定要清空本人全部错题记录吗？此操作不可撤销。"),
                            U8("清空错题本"), MB_YESNO | MB_ICONWARNING) == IDYES) {
                int n = ClearWrongsByUser(g_ui.currentUser.id);
                UIRefreshWrongView();
                UISetStatus(U8F("已清空 %d 条错题记录。", n));
            }
            return 1;
        }
    }
    return 0;
}

/* ---------- 个人成绩 ---------- */
/* 【报告代码⑦ 排行榜统计】GUI 个人成绩列表、最高分与平均分统计 */
#define S_TITLE   (ID_SCORE_BASE + 1)
#define S_LIST    (ID_SCORE_BASE + 2)
#define S_SUMMARY (ID_SCORE_BASE + 3)
#define S_REFRESH (ID_SCORE_BASE + 4)

static HWND g_scorePanel = NULL;

void UIInitScorePanel(HWND panel) {
    const char *headers[] = {"场次编号", "提交时间", "总分", "答对", "答对率", "总用时", "组别", "姓名"};
    const int widths[]    = {118, 160, 96, 106, 96, 96, 120, 92};
    g_scorePanel = panel;
    UIMakeLabel(panel, S_TITLE, "个人成绩查询", 32, 20, 400, 36, 0);
    SendMessageW(GetDlgItem(panel, S_TITLE), WM_SETFONT, (WPARAM)g_ui.hFontTitle, TRUE);
    UIMakeButton(panel, S_REFRESH, "刷新", 812, 22, 104, 36, 0);
    UIMakeListView(panel, S_LIST, 32, 68, 884, 420, headers, widths, 8);
    UIMakeLabel(panel, S_SUMMARY, "", 32, 506, 884, 60, 0);
}

void UIRefreshScoreView(void) {
    HWND lv = GetDlgItem(g_scorePanel, S_LIST);
    int i, cnt = 0;
    double best = -1.0, sum = 0.0;
    char buf[512];
    UIClearListView(lv);
    for (i = g_scoreCount - 1; i >= 0; --i) {
        const char *cols[8];
        char c2[24], c3[24], c4[24], c5[24], timeBuf[32] = "未知时间";
        struct tm *tmInfo;
        if (strcmp(g_scores[i].id, g_ui.currentUser.id) != 0) continue;
        tmInfo = localtime(&g_scores[i].submitTime);
        if (tmInfo) strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M:%S", tmInfo);
        sprintf(c2, "%.2f", g_scores[i].totalScore);
        sprintf(c3, "%d/%d", g_scores[i].rightCount, g_scores[i].totalCount);
        sprintf(c4, "%.1f%%", g_scores[i].accuracy);
        sprintf(c5, "%d 秒", g_scores[i].totalUsedSec);
        cols[0] = g_scores[i].matchId;
        cols[1] = timeBuf;
        cols[2] = c2; cols[3] = c3; cols[4] = c4; cols[5] = c5;
        cols[6] = g_scores[i].group;
        cols[7] = g_scores[i].name;
        UIAddListViewRow(lv, cnt, cols, 8);
        if (g_scores[i].totalScore > best) best = g_scores[i].totalScore;
        sum += g_scores[i].totalScore;
        cnt++;
    }
    if (cnt == 0) {
        UISetText(GetDlgItem(g_scorePanel, S_SUMMARY),
                  U8F("当前账号 %s（%s）暂无竞赛成绩，请先参加一场竞赛。",
                      g_ui.currentUser.id, g_ui.currentUser.name));
    } else {
        sprintf(buf, "当前账号 %s（%s）  |  共 %d 次参赛记录   |   最高分：%.2f   |   平均分：%.2f",
                g_ui.currentUser.id, g_ui.currentUser.name, cnt, best, sum / cnt);
        UISetText(GetDlgItem(g_scorePanel, S_SUMMARY), buf);
    }
}

int UIHandleScoreMsg(HWND panel, UINT msg, WPARAM wp, LPARAM lp) {
    (void)panel; (void)lp;
    if (msg == WM_COMMAND && LOWORD(wp) == S_REFRESH) {
        UIRefreshScoreView();
        UISetStatus("个人成绩已刷新。");
        return 1;
    }
    return 0;
}

/* ---------- 分类题库 ---------- */
#define B_TITLE   (ID_QBANK_BASE + 1)
#define B_CATS    (ID_QBANK_BASE + 2)
#define B_LIST    (ID_QBANK_BASE + 3)
#define B_DETAIL  (ID_QBANK_BASE + 4)
#define B_SUMMARY (ID_QBANK_BASE + 5)
#define B_REFRESH (ID_QBANK_BASE + 6)
#define B_CATLABEL (ID_QBANK_BASE + 7)
#define B_TIP     (ID_QBANK_BASE + 8)

static HWND g_qbankPanel = NULL;
static int  g_qbankCat = 0;   /* 0 为全部类别（按分类分组），1~CAT_COUNT 为指定类别 */

static void ShowQBankDetail(int row) {
    HWND lv = GetDlgItem(g_qbankPanel, B_LIST);
    HWND detail = GetDlgItem(g_qbankPanel, B_DETAIL);
    WCHAR wid[32] = L"";
    Question *q;
    char buf[2048];
    int len = 0, i;

    if (row < 0 || lv == NULL) {
        UISetText(detail, "点击题目列表中的任意一行，可查看完整题干、选项、正确答案与解析。");
        return;
    }
    ListView_GetItemText(lv, row, 0, wid, 32);
    q = FindQuestionById(atoi(ToUtf8(wid)));
    if (q == NULL) {
        UISetText(detail, "未找到该题目，请刷新分类题库。");
        return;
    }
    len += sprintf(buf + len, "[第 %d 题] 类别：%s | 题型：%s | 难度：%s | 满分：%.1f 分\n\n",
                   q->id, CategoryName(q->category), TypeName(q->type),
                   DifficultyName(q->difficulty), QuestionFullScore(q));
    len += sprintf(buf + len, "%s\n\n", q->stem);
    for (i = 0; i < 4; ++i) {
        if (q->opt[i][0]) {
            len += sprintf(buf + len, "  %s\n", q->opt[i]);
        }
    }
    len += sprintf(buf + len, "\n正确答案：%s\n\n【解析】%s", q->answer, q->explain);
    if (len >= (int)sizeof(buf)) len = (int)sizeof(buf) - 1;
    buf[len] = '\0';
    UISetText(detail, buf);
}

static void AddQBankRow(HWND lv, int index, const Question *q) {
    char c0[16], stem[200];
    const char *cols[5];
    sprintf(c0, "%d", q->id);
    SafeCopy(stem, q->stem, sizeof(stem) - 3);
    if (strlen(q->stem) > sizeof(stem) - 3) strcat(stem, "...");
    cols[0] = c0;
    cols[1] = CategoryName(q->category);
    cols[2] = TypeName(q->type);
    cols[3] = DifficultyName(q->difficulty);
    cols[4] = stem;
    UIAddListViewRow(lv, index, cols, 5);
}

static void RefreshQBankCatList(void) {
    HWND lb = GetDlgItem(g_qbankPanel, B_CATS);
    char item[64];
    int c;
    if (lb == NULL) return;
    SendMessageW(lb, LB_RESETCONTENT, 0, 0);
    SendMessageW(lb, LB_ADDSTRING, 0,
                 (LPARAM)U8FW("全部类别（%d 题）", CountQuestionsBy(0, 0, 0)));
    for (c = 1; c <= CAT_COUNT; ++c) {
        sprintf(item, "%s（%d 题）", CategoryName(c), CountQuestionsBy(0, c, 0));
        SendMessageW(lb, LB_ADDSTRING, 0, (LPARAM)U8(item));
    }
    SendMessageW(lb, LB_SETCURSEL, g_qbankCat, 0);
}

void UIRefreshQBankView(void) {
    HWND lv = GetDlgItem(g_qbankPanel, B_LIST);
    Question *p;
    int c, count = 0;

    UIClearListView(lv);
    if (g_qbankCat == 0) {
        for (c = 1; c <= CAT_COUNT; ++c) {
            for (p = g_qHead; p != NULL; p = p->next) {
                if (p->category == c) AddQBankRow(lv, count++, p);
            }
        }
        UISetText(GetDlgItem(g_qbankPanel, B_SUMMARY),
                  U8F("题库共 %d 题，已按六大类别分组显示；点击题目可查看选项与解析。", count));
    } else {
        for (p = g_qHead; p != NULL; p = p->next) {
            if (p->category == g_qbankCat) AddQBankRow(lv, count++, p);
        }
        UISetText(GetDlgItem(g_qbankPanel, B_SUMMARY),
                  U8F("%s类别共 %d 题（题库总计 %d 题）；点击题目可查看选项与解析。",
                      CategoryName(g_qbankCat), count, CountQuestionsBy(0, 0, 0)));
    }
    if (count > 0) {
        ListView_SetItemState(lv, 0, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        ShowQBankDetail(0);
    } else {
        ShowQBankDetail(-1);
    }
    RefreshQBankCatList();
    UISetStatus(U8F("分类题库已加载，当前显示 %d 题。", count));
}

void UIInitQBankPanel(HWND panel) {
    const char *headers[] = {"题号", "类别", "题型", "难度", "题干摘要"};
    const int widths[]    = {64, 96, 72, 72, 372};

    g_qbankPanel = panel;
    g_qbankCat = 0;
    UIMakeLabel(panel, B_TITLE, "分类题库", 32, 16, 300, 36, 0);
    SendMessageW(GetDlgItem(panel, B_TITLE), WM_SETFONT, (WPARAM)g_ui.hFontTitle, TRUE);
    UIMakeLabel(panel, B_CATLABEL, "题目分类", 32, 62, 196, 24, 0);

    UIMakeControl(panel, "LISTBOX", "",
                  WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | LBS_NOTIFY | LBS_HASSTRINGS,
                  32, 88, 196, 274, B_CATS);
    RefreshQBankCatList();

    UIMakeListView(panel, B_LIST, 240, 66, 676, 296, headers, widths, 5);
    UIMakeLabel(panel, B_SUMMARY, "", 32, 372, 760, 28, 0);
    UIMakeButton(panel, B_REFRESH, "刷新", 812, 368, 104, 34, 0);
    UIMakeEdit(panel, B_DETAIL, "", 32, 408, 884, 200,
               ES_MULTILINE | ES_READONLY | ES_WANTRETURN | ES_AUTOVSCROLL);
    UIMakeLabel(panel, B_TIP, "选择左侧类别即可分类查看全部题目；点击题目行可查看完整选项、正确答案与解析。",
                32, 612, 884, 24, 0);
    SendMessageW(GetDlgItem(panel, B_TIP), WM_SETFONT, (WPARAM)g_ui.hFontSmall, TRUE);
}

int UIHandleQBankMsg(HWND panel, UINT msg, WPARAM wp, LPARAM lp) {
    (void)panel;
    if (msg == WM_COMMAND) {
        int id = LOWORD(wp);
        if (id == B_CATS && HIWORD(wp) == LBN_SELCHANGE) {
            int sel = (int)SendMessageW(GetDlgItem(panel, B_CATS), LB_GETCURSEL, 0, 0);
            g_qbankCat = (sel >= 0 && sel <= CAT_COUNT) ? sel : 0;
            UIRefreshQBankView();
            return 1;
        }
        if (id == B_REFRESH) {
            UIRefreshQBankView();
            UISetStatus("分类题库已刷新。");
            return 1;
        }
    }
    if (msg == WM_NOTIFY) {
        NMHDR *nm = (NMHDR *)lp;
        if (nm->code == LVN_ITEMCHANGED && nm->idFrom == B_LIST) {
            NMLISTVIEW *nmlv = (NMLISTVIEW *)lp;
            if (nmlv->uNewState & LVIS_SELECTED) ShowQBankDetail(nmlv->iItem);
        }
    }
    return 0;
}
