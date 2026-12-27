/* ui_exam.c —— Win32 限时答题、即时反馈与成绩结算（纯 C） */
#include "ui_util.h"
#include "exam.h"
#include "question.h"
#include "wrong.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

#define E_INTRO_TEXT  (ID_EXAM_BASE + 1)
#define E_BTN_START   (ID_EXAM_BASE + 2)
#define E_QINDEX      (ID_EXAM_BASE + 10)
#define E_QMETA       (ID_EXAM_BASE + 11)
#define E_TIMER       (ID_EXAM_BASE + 12)
#define E_PROGRESS    (ID_EXAM_BASE + 13)
#define E_STEM        (ID_EXAM_BASE + 14)
#define E_STEM_LABEL  (ID_EXAM_BASE + 40)
#define E_OPT0        (ID_EXAM_BASE + 15)
#define E_SUBMIT      (ID_EXAM_BASE + 19)
#define E_HINT        (ID_EXAM_BASE + 20)
#define E_FB_TITLE    (ID_EXAM_BASE + 21)
#define E_FB_DETAIL   (ID_EXAM_BASE + 22)
#define E_RES_TITLE   (ID_EXAM_BASE + 30)
#define E_RES_DETAIL  (ID_EXAM_BASE + 31)
#define E_RES_RANK    (ID_EXAM_BASE + 32)
#define E_RES_AGAIN   (ID_EXAM_BASE + 33)
#define E_RES_BACK    (ID_EXAM_BASE + 34)

typedef struct {
    int    paper[MAX_PAPER];
    int    n;
    int    idx;
    int    rightCount;
    double totalScore;
    int    totalUsedSec;
    char   matchId[32];
    time_t qStart;
    int    phase;        /* 0 介绍 1 答题 2 反馈 3 结算 */
    int    urgent;
} ExamState;

static ExamState ex;
static HWND g_panelExam = NULL;
static HWND g_opt[4];
static HWND g_btnSubmit = NULL;
static HWND g_timerLabel = NULL;

void LoadQuestionUI(int idx);
void SubmitAnswer(int timeout);
void FinishExamUI(void);

int UIExamIsUrgent(void) {
    return (ex.phase == 1 && ex.urgent);
}

static void SetExamPhase(int phase) {
    int i;
    ex.phase = phase;
    ShowWindow(GetDlgItem(g_panelExam, E_INTRO_TEXT), phase == 0 ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(g_panelExam, E_BTN_START), phase == 0 ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(g_panelExam, E_QINDEX), (phase == 1 || phase == 2) ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(g_panelExam, E_QMETA), (phase == 1 || phase == 2) ? SW_SHOW : SW_HIDE);
    ShowWindow(g_timerLabel, (phase == 1 || phase == 2) ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(g_panelExam, E_PROGRESS), (phase == 1 || phase == 2) ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(g_panelExam, E_STEM), (phase == 1 || phase == 2) ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(g_panelExam, E_STEM_LABEL), (phase == 1 || phase == 2) ? SW_SHOW : SW_HIDE);
    for (i = 0; i < 4; ++i) {
        if (g_opt[i]) {
            ShowWindow(g_opt[i], (phase == 1 || phase == 2) ? SW_SHOW : SW_HIDE);
            EnableWindow(g_opt[i], phase == 1 ? TRUE : FALSE);
        }
    }
    ShowWindow(GetDlgItem(g_panelExam, E_HINT), phase == 1 ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(g_panelExam, E_FB_TITLE), phase == 2 ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(g_panelExam, E_FB_DETAIL), phase == 2 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_btnSubmit, (phase == 1 || phase == 2) ? SW_SHOW : SW_HIDE);
    UISetText(g_btnSubmit, phase == 2 ? "下一题" : "提交本题");
    EnableWindow(g_btnSubmit, (phase == 1 || phase == 2) ? TRUE : FALSE);
    ShowWindow(GetDlgItem(g_panelExam, E_RES_TITLE), phase == 3 ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(g_panelExam, E_RES_DETAIL), phase == 3 ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(g_panelExam, E_RES_RANK), phase == 3 ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(g_panelExam, E_RES_AGAIN), phase == 3 ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(g_panelExam, E_RES_BACK), phase == 3 ? SW_SHOW : SW_HIDE);
    if (ex.urgent) ex.urgent = 0;
    InvalidateRect(g_panelExam, NULL, TRUE);
}

/* 【报告代码④ 后台菜单与限时设置】GUI 每题倒计时刷新与超时自动提交 */
static void UpdateTimerLabel(void) {
    int elapsed = (int)difftime(time(NULL), ex.qStart);
    int remain = g_timeLimit - elapsed;
    if (remain < 0) remain = 0;
    ex.urgent = (remain <= 10);
    UISetText(g_timerLabel, U8F("剩余 %d 秒", remain));
    InvalidateRect(g_timerLabel, NULL, TRUE);
    if (remain <= 0 && ex.phase == 1) SubmitAnswer(1);
}

void UIInitExamPanel(HWND panel) {
    int i;
    g_panelExam = panel;
    for (i = 0; i < 4; ++i) g_opt[i] = NULL;

    /* 【报告代码⑩ 组卷算法测试与调参】首页组卷配额与计分/限时规则说明（对照验证依据） */
    /* 首页介绍 */
    UIMakeLabel(panel, E_INTRO_TEXT,
        "欢迎参加环境知识问答竞赛！\n\n"
        "竞赛采用分层随机组卷：单选 5 题、多选 3 题、判断 2 题，共 10 题，\n"
        "覆盖水、大气、土壤、生态、垃圾分类、碳中和六大主题，难度按简单/中等/困难配额抽取。\n\n"
        "计分规则：答对加本题满分，答错扣本题满分的一半，不答或超时得 0 分，总分下限为 0。\n"
        "每题限时由管理员设置（默认 20 秒），倒计时结束将自动提交；\n"
        "每题提交后立即显示正确答案与解析，答错或超时自动写入个人错题本。\n\n"
        "答题时：单选/判断请点选一项，多选可点选多项，点击「提交本题」或按回车确认。",
        36, 48, 876, 400, 0);
    SendMessageW(GetDlgItem(panel, E_INTRO_TEXT), WM_SETFONT, (WPARAM)g_ui.hFont, TRUE);
    UIMakeButton(panel, E_BTN_START, "开始竞赛", 36, 480, 200, 48, BS_DEFPUSHBUTTON);

    /* 答题阶段 */
    UIMakeLabel(panel, E_QINDEX, "", 32, 24, 180, 32, 0);
    SendMessageW(GetDlgItem(panel, E_QINDEX), WM_SETFONT, (WPARAM)g_ui.hFontBold, TRUE);
    UIMakeLabel(panel, E_QMETA, "", 216, 26, 440, 28, 0);
    g_timerLabel = UIMakeLabel(panel, E_TIMER, "剩余 20 秒", 680, 8, 256, 56,
                               SS_RIGHT | SS_CENTERIMAGE);
    SendMessageW(g_timerLabel, WM_SETFONT, (WPARAM)g_ui.hFontBig, TRUE);
    {
        HWND bar = UIMakeControl(panel, "msctls_progress32", "",
                                 WS_CHILD | WS_VISIBLE | PBS_SMOOTH,
                                 32, 66, 884, 12, E_PROGRESS);
        SendMessageW(bar, PBM_SETBARCOLOR, 0, (LPARAM)UI_RGB_CYAN);
        SendMessageW(bar, PBM_SETBKCOLOR, 0, (LPARAM)UI_RGB_CARD);
    }
    UIMakeLabel(panel, E_STEM_LABEL, "题 目", 32, 92, 100, 22, 0);
    UIMakeEdit(panel, E_STEM, "", 32, 118, 884, 84,
               ES_MULTILINE | ES_READONLY | ES_WANTRETURN | ES_AUTOVSCROLL);
    SendMessageW(GetDlgItem(panel, E_STEM), WM_SETFONT, (WPARAM)g_ui.hFontBold, TRUE);

    for (i = 0; i < 4; ++i) {
        g_opt[i] = UIMakeControl(panel, "BUTTON", "",
                                 WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | WS_TABSTOP,
                                 32, 218 + i * 56, 884, 48, E_OPT0 + i);
        SendMessageW(g_opt[i], WM_SETFONT, (WPARAM)g_ui.hFont, TRUE);
    }
    UIMakeLabel(panel, E_HINT, "提示：单选/判断点选一项；多选点选多项；提交后可查看解析。",
                32, 456, 680, 34, 0);
    g_btnSubmit = UIMakeButton(panel, E_SUBMIT, "提交本题", 748, 450, 168, 42, 0);

    /* 即时反馈 */
    UIMakeLabel(panel, E_FB_TITLE, "", 32, 496, 884, 26, 0);
    SendMessageW(GetDlgItem(panel, E_FB_TITLE), WM_SETFONT, (WPARAM)g_ui.hFontBold, TRUE);
    UIMakeEdit(panel, E_FB_DETAIL, "", 32, 524, 884, 100,
               ES_MULTILINE | ES_READONLY | ES_WANTRETURN | ES_AUTOVSCROLL);

    /* 结算阶段 */
    UIMakeLabel(panel, E_RES_TITLE, "本场竞赛结算", 60, 64, 828, 44, 0);
    SendMessageW(GetDlgItem(panel, E_RES_TITLE), WM_SETFONT, (WPARAM)g_ui.hFontTitle, TRUE);
    UIMakeEdit(panel, E_RES_DETAIL, "", 60, 128, 828, 280,
               ES_MULTILINE | ES_READONLY | ES_WANTRETURN | ES_AUTOVSCROLL);
    SendMessageW(GetDlgItem(panel, E_RES_DETAIL), WM_SETFONT, (WPARAM)g_ui.hFont, TRUE);
    UIMakeButton(panel, E_RES_RANK, "查看排行榜", 60, 444, 180, 46, 0);
    UIMakeButton(panel, E_RES_AGAIN, "再来一场", 264, 444, 180, 46, 0);
    UIMakeButton(panel, E_RES_BACK, "返回首页", 468, 444, 180, 46, 0);

    ex.phase = -1;
    SetExamPhase(0);
}

/* 【报告代码⑨ 随机组卷、限时答题与判分计分】GUI 组卷与会话初始化 */
static void StartExamUI(void) {
    int n;
    n = MakePaper(ex.paper);
    if (n <= 0) {
        UIMsgBox(g_panelExam, "题库为空，无法开始竞赛，请先由管理员录入题目。",
                 "无法开始", MB_OK | MB_ICONWARNING);
        return;
    }
    /* 只重置会话状态，保留上面 MakePaper 生成的试卷数组 */
    ex.idx = 0;
    ex.rightCount = 0;
    ex.totalScore = 0.0;
    ex.totalUsedSec = 0;
    ex.qStart = 0;
    ex.phase = -1;
    ex.urgent = 0;
    ex.n = n;
    sprintf(ex.matchId, "M%ld", (long)time(NULL));
    SendMessageW(GetDlgItem(g_panelExam, E_PROGRESS), PBM_SETRANGE, 0, MAKELPARAM(0, n));
    /* 【报告代码⑩ 组卷算法测试与调参】题库规模不足时的实际组卷题量提示 */
    if (n < EXAM_COUNT) {
        UISetStatus(U8F("提示：题库仅能抽出 %d 题（不足 %d 题），已按实际题量组卷。", n, EXAM_COUNT));
    }
    LoadQuestionUI(0);
}

static void SetOptionMode(int multi) {
    int i;
    for (i = 0; i < 4; ++i) {
        DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP |
                      (multi ? BS_AUTOCHECKBOX : BS_AUTORADIOBUTTON) |
                      (i == 0 && !multi ? WS_GROUP : 0);
        SetWindowLongPtrW(g_opt[i], GWL_STYLE, (LONG_PTR)style);
        InvalidateRect(g_opt[i], NULL, TRUE);
    }
}

/* 【报告代码⑨ 随机组卷、限时答题与判分计分】加载当前题并启动每题倒计时 */
void LoadQuestionUI(int idx) {
    Question *q = FindQuestionById(ex.paper[idx]);
    int i;
    if (q == NULL) {
        if (idx + 1 < ex.n) LoadQuestionUI(idx + 1);
        else FinishExamUI();
        return;
    }
    ex.idx = idx;
    UISetText(GetDlgItem(g_panelExam, E_QINDEX), U8F("第 %d / %d 题", idx + 1, ex.n));
    UISetText(GetDlgItem(g_panelExam, E_QMETA),
              U8F("题型：%s   |   类别：%s   |   难度：%s   |   满分：%.1f 分",
                  TypeName(q->type), CategoryName(q->category),
                  DifficultyName(q->difficulty), QuestionFullScore(q)));
    UISetText(GetDlgItem(g_panelExam, E_STEM), q->stem);
    SetOptionMode(q->type == TYPE_MULTI);
    for (i = 0; i < 4; ++i) {
        SendMessageW(g_opt[i], BM_SETCHECK, BST_UNCHECKED, 0);
        if (q->type == TYPE_JUDGE && i >= 2) {
            ShowWindow(g_opt[i], SW_HIDE);
        } else {
            ShowWindow(g_opt[i], SW_SHOW);
            UISetText(g_opt[i], q->opt[i][0] ? q->opt[i] : "");
        }
    }
    SendMessageW(GetDlgItem(g_panelExam, E_PROGRESS), PBM_SETPOS, idx, 0);
    UISetText(GetDlgItem(g_panelExam, E_FB_TITLE), "");
    UISetText(GetDlgItem(g_panelExam, E_FB_DETAIL), "");
    SetExamPhase(1);
    ex.qStart = time(NULL);
    UpdateTimerLabel();
    SetTimer(g_panelExam, ID_TIMER_EXAM, 1000, NULL);   /* 【报告代码④ 后台菜单与限时设置】每秒触发倒计时 */
    UISetStatus(U8F("正在作答第 %d / %d 题，每题限时 %d 秒。", idx + 1, ex.n, g_timeLimit));
}

/* 【报告代码⑨ 随机组卷、限时答题与判分计分】答案规范化、调用 GradeOne 判分并即时反馈 */
void SubmitAnswer(int timeout) {
    Question *q;
    char ans[MAX_ANS] = "";
    int i, correct = 0, usedSec;
    double score;
    if (ex.phase != 1) return;
    KillTimer(g_panelExam, ID_TIMER_EXAM);
    ex.urgent = 0;
    usedSec = (int)difftime(time(NULL), ex.qStart);
    if (usedSec > g_timeLimit) usedSec = g_timeLimit;   /* 【报告代码④ 后台菜单与限时设置】作答用时不超过每题限时 */
    if (usedSec < 0) usedSec = 0;

    if (!timeout) {
        int len = 0;
        for (i = 0; i < 4; ++i) {
            if (SendMessageW(g_opt[i], BM_GETCHECK, 0, 0) == BST_CHECKED) {
                ans[len++] = (char)('A' + i);
            }
        }
        ans[len] = '\0';
        NormalizeAnswer(ans);
    }
    q = FindQuestionById(ex.paper[ex.idx]);
    if (q == NULL) {
        if (ex.idx + 1 < ex.n) LoadQuestionUI(ex.idx + 1);
        else FinishExamUI();
        return;
    }
    score = GradeOne(q, ans, &correct);
    if (correct) ex.rightCount++;
    ex.totalScore += score;
    ex.totalUsedSec += usedSec;

    if (!correct) {
        AddWrongRecord(g_ui.currentUser.id, q->id, ans, q->answer, timeout);
        SaveWrongs();
    }

    if (timeout) {
        UISetText(GetDlgItem(g_panelExam, E_FB_TITLE), "超时自动跳过，本题 0 分");
    } else if (ans[0] == '\0') {
        UISetText(GetDlgItem(g_panelExam, E_FB_TITLE), "未作答，本题 0 分");
    } else if (correct) {
        UISetText(GetDlgItem(g_panelExam, E_FB_TITLE), U8F("回答正确！+%.1f 分", score));
    } else {
        UISetText(GetDlgItem(g_panelExam, E_FB_TITLE), U8F("回答错误！%.1f 分", score));
    }
    UISetText(GetDlgItem(g_panelExam, E_FB_DETAIL),
              U8F("你的答案：%s%s\n正确答案：%s    本题满分：%.1f 分    用时：%d 秒\n\n【解析】%s",
                  ans[0] ? ans : "（未作答）", timeout ? "（超时自动跳过）" : "",
                  q->answer, QuestionFullScore(q), usedSec, q->explain));
    UISetText(g_btnSubmit, ex.idx + 1 < ex.n ? "下一题" : "查看结算");
    SetExamPhase(2);
    UISetStatus(correct ? "回答正确，已进入下一题准备。" : "已记录至错题本，可随时回顾解析。");
}

/* 【报告代码⑨ 随机组卷、限时答题与判分计分】总分汇总、下限归零与成绩保存 */
void FinishExamUI(void) {
    ScoreRecord s;
    double total = ex.totalScore;
    int saved;
    if (total < 0.0) total = 0.0;
    memset(&s, 0, sizeof(s));
    strcpy(s.matchId, ex.matchId);
    strcpy(s.id, g_ui.currentUser.id);
    strcpy(s.name, g_ui.currentUser.name);
    strcpy(s.group, g_ui.currentUser.group);
    s.submitTime = time(NULL);
    s.totalScore = total;
    s.rightCount = ex.rightCount;
    s.totalCount = ex.n;
    s.accuracy = (ex.n > 0) ? (ex.rightCount * 100.0 / ex.n) : 0.0;
    s.totalUsedSec = ex.totalUsedSec;
    saved = SaveScoreRecord(&s);

    UISetText(GetDlgItem(g_panelExam, E_RES_DETAIL),
              U8F("比赛编号：%s\n选手：%s（%s | %s）\n\n"
                  "总分：%.2f 分\n答对题数：%d / %d\n答对率：%.1f%%\n总用时：%d 秒\n\n"
                  "本场错题已写入个人错题本，可在「错题回顾」中查看详细解析。%s",
                  s.matchId, s.name, s.id, s.group,
                  s.totalScore, s.rightCount, s.totalCount, s.accuracy, s.totalUsedSec,
                  saved ? "" : "\n[警告] 成绩记录已满，本次成绩未保存。"));
    SetExamPhase(3);
    UISetStatus(U8F("竞赛结束，总分 %.2f 分，成绩已保存。", s.totalScore));
}

void UIRefreshExamView(void) {
    if (ex.phase == 0 || ex.phase == 3) {
        UISetStatus(U8F("当前选手：%s（%s） | 每题限时 %d 秒",
                        g_ui.currentUser.name, g_ui.currentUser.id, g_timeLimit));
    }
}

/* 【报告代码⑨ 随机组卷、限时答题与判分计分】答题按键/提交/计时消息分发 */
int UIHandleExamMsg(HWND panel, UINT msg, WPARAM wp, LPARAM lp) {
    int id = LOWORD(wp);
    (void)panel;
    /* 【报告代码④ 后台菜单与限时设置】WM_TIMER 驱动 GUI 倒计时 */
    if (msg == WM_TIMER && wp == ID_TIMER_EXAM) {
        UpdateTimerLabel();
        return 1;
    }
    if (msg == WM_COMMAND) {
        if (id == IDOK && (ex.phase == 1 || ex.phase == 2)) {
            if (ex.phase == 1) SubmitAnswer(0);
            else if (ex.idx + 1 < ex.n) LoadQuestionUI(ex.idx + 1);
            else FinishExamUI();
            return 1;
        }
        if (id == E_BTN_START) { StartExamUI(); return 1; }
        if (id == E_SUBMIT) {
            if (ex.phase == 1) SubmitAnswer(0);
            else if (ex.phase == 2) {
                if (ex.idx + 1 < ex.n) LoadQuestionUI(ex.idx + 1);
                else FinishExamUI();
            }
            return 1;
        }
        if (id == E_RES_RANK) { UIShowView(VIEW_RANK); return 1; }
        if (id == E_RES_AGAIN) { StartExamUI(); return 1; }
        if (id == E_RES_BACK) { SetExamPhase(0); UIRefreshView(VIEW_EXAM); return 1; }
    }
    return 0;
}
