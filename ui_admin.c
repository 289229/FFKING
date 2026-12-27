/* ui_admin.c —— 管理员视图：题库管理、用户管理、历史成绩、系统设置（纯 C） */
#include "ui_util.h"
#include "question.h"
#include "auth.h"
#include "score.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

/* ================= 题库管理 ================= */
/* 【报告代码③ 题库维护与答案规范化】GUI 题库管理面板：筛选、列表、题量统计与增删录入入口 */
#define Q_TITLE   (ID_QUEST_BASE + 1)
#define Q_TYPE    (ID_QUEST_BASE + 2)
#define Q_CAT     (ID_QUEST_BASE + 3)
#define Q_DIFF    (ID_QUEST_BASE + 4)
#define Q_QUERY   (ID_QUEST_BASE + 5)
#define Q_ALL     (ID_QUEST_BASE + 6)
#define Q_LIST    (ID_QUEST_BASE + 7)
#define Q_ADD     (ID_QUEST_BASE + 8)
#define Q_MOD     (ID_QUEST_BASE + 9)
#define Q_DEL     (ID_QUEST_BASE + 10)
#define Q_STATS   (ID_QUEST_BASE + 11)

static HWND g_questPanel = NULL;

static int ComboValue(HWND combo) {
    int idx = (int)SendMessageW(combo, CB_GETCURSEL, 0, 0);
    return idx < 0 ? 0 : idx;
}

static void ShowQuestionStats(void) {
    char buf[2048];
    int len = 0, c, d;
    len += sprintf(buf + len, "题库题量统计（共 %d 题）\n", CountQuestionsBy(0, 0, 0));
    len += sprintf(buf + len, "%-10s %-8s %-8s %-8s %-8s\n", "类别", "单选", "多选", "判断", "合计");
    for (c = 1; c <= CAT_COUNT; ++c) {
        int s = CountQuestionsBy(TYPE_SINGLE, c, 0);
        int m = CountQuestionsBy(TYPE_MULTI, c, 0);
        int j = CountQuestionsBy(TYPE_JUDGE, c, 0);
        len += sprintf(buf + len, "%-10s %-8d %-8d %-8d %-8d\n",
                       CategoryName(c), s, m, j, s + m + j);
    }
    len += sprintf(buf + len, "难度分布：");
    for (d = 1; d <= 3; ++d) {
        len += sprintf(buf + len, "  %s %d 题  |", DifficultyName(d), CountQuestionsBy(0, 0, d));
    }
    /* 【报告代码⑩ 组卷算法测试与调参】GUI 题库统计中的组卷需求与顺延提示 */
    len += sprintf(buf + len, "\n组卷需求：单选 %d、多选 %d、判断 %d（共 %d 题）；不足时自动顺延补齐。",
                   Q_SINGLE, Q_MULTI, Q_JUDGE, EXAM_COUNT);
    UISetText(GetDlgItem(g_questPanel, Q_STATS), buf);
}

void UIRefreshQuestionsView(void) {
    HWND lv = GetDlgItem(g_questPanel, Q_LIST);
    int type = ComboValue(GetDlgItem(g_questPanel, Q_TYPE));
    int cat  = ComboValue(GetDlgItem(g_questPanel, Q_CAT));
    int diff = ComboValue(GetDlgItem(g_questPanel, Q_DIFF));
    Question *p;
    int count = 0;
    UIClearListView(lv);
    for (p = g_qHead; p != NULL; p = p->next) {
        char c0[16], c4[24], stem[200];
        const char *cols[7];
        if ((type && p->type != type) || (cat && p->category != cat) || (diff && p->difficulty != diff)) continue;
        sprintf(c0, "%d", p->id);
        sprintf(c4, "%.1f", QuestionFullScore(p));
        SafeCopy(stem, p->stem, sizeof(stem) - 3);
        if (strlen(p->stem) > sizeof(stem) - 3) strcat(stem, "...");
        cols[0] = c0;
        cols[1] = TypeName(p->type);
        cols[2] = CategoryName(p->category);
        cols[3] = DifficultyName(p->difficulty);
        cols[4] = c4;
        cols[5] = p->answer;
        cols[6] = stem;
        UIAddListViewRow(lv, count++, cols, 7);
    }
    ShowQuestionStats();
    UISetStatus(U8F("题库共 %d 题，当前筛选显示 %d 题。", CountQuestionsBy(0, 0, 0), count));
}

void UIInitQuestionsPanel(HWND panel) {
    const char *headers[] = {"题号", "题型", "类别", "难度", "满分", "答案", "题干"};
    const int widths[]    = {70, 76, 100, 76, 76, 90, 396};
    const char *types[]   = {"不限题型", "单选", "多选", "判断"};
    const char *cats[]    = {"不限类别", "水", "大气", "土壤", "生态", "垃圾分类", "碳中和"};
    const char *diffs[]   = {"不限难度", "简单", "中等", "困难"};
    g_questPanel = panel;
    UIMakeLabel(panel, Q_TITLE, "题库管理", 32, 18, 240, 36, 0);
    SendMessageW(GetDlgItem(panel, Q_TITLE), WM_SETFONT, (WPARAM)g_ui.hFontTitle, TRUE);
    UIMakeCombo(panel, Q_TYPE, 32, 66, 150, 32);
    UIAddComboItems(GetDlgItem(panel, Q_TYPE), types, 4);
    UIMakeCombo(panel, Q_CAT, 194, 66, 150, 32);
    UIAddComboItems(GetDlgItem(panel, Q_CAT), cats, 7);
    UIMakeCombo(panel, Q_DIFF, 356, 66, 150, 32);
    UIAddComboItems(GetDlgItem(panel, Q_DIFF), diffs, 4);
    UIMakeButton(panel, Q_QUERY, "查询", 520, 64, 96, 36, 0);
    UIMakeButton(panel, Q_ALL, "显示全部", 628, 64, 108, 36, 0);
    UIMakeListView(panel, Q_LIST, 32, 112, 884, 336, headers, widths, 7);
    UIMakeButton(panel, Q_ADD, "录入题目", 32, 462, 128, 38, 0);
    UIMakeButton(panel, Q_MOD, "修改题目", 172, 462, 128, 38, 0);
    UIMakeButton(panel, Q_DEL, "删除题目", 312, 462, 128, 38, 0);
    UIMakeEdit(panel, Q_STATS, "", 32, 512, 884, 112,
               ES_MULTILINE | ES_READONLY | ES_WANTRETURN | ES_AUTOVSCROLL);
    SendMessageW(GetDlgItem(panel, Q_STATS), WM_SETFONT, (WPARAM)g_ui.hFontSmall, TRUE);
}

/* ---------- 题目编辑模态窗口 ---------- */
/* 【报告代码③ 题库维护与答案规范化】GUI 题目新增/修改弹窗，提交时调用 QuestionAdd / QuestionModify */
#define QE_TYPE    (ID_QEDIT_BASE + 1)
#define QE_CAT     (ID_QEDIT_BASE + 2)
#define QE_DIFF    (ID_QEDIT_BASE + 3)
#define QE_STEM    (ID_QEDIT_BASE + 4)
#define QE_OPT0    (ID_QEDIT_BASE + 5)
#define QE_OPT1    (ID_QEDIT_BASE + 6)
#define QE_OPT2    (ID_QEDIT_BASE + 7)
#define QE_OPT3    (ID_QEDIT_BASE + 8)
#define QE_ANS     (ID_QEDIT_BASE + 9)
#define QE_EXPLAIN (ID_QEDIT_BASE + 10)
#define QE_OK      (ID_QEDIT_BASE + 11)
#define QE_CANCEL  (ID_QEDIT_BASE + 12)

#define QE_W 620
#define QE_H 604

static HWND g_hQEdit = NULL;
static int  g_qEditDone = 0;
static int  g_qEditId = 0;

static void QEGetText(int id, char *buf, int size) {
    WCHAR w[1024];
    w[0] = L'\0';
    GetWindowTextW(GetDlgItem(g_hQEdit, id), w, 1024);
    SafeCopy(buf, ToUtf8(w), size);
}

static void QESetMode(int mode) {
    int isJudge = (mode == 2);
    EnableWindow(GetDlgItem(g_hQEdit, QE_OPT2), !isJudge);
    EnableWindow(GetDlgItem(g_hQEdit, QE_OPT3), !isJudge);
    if (isJudge) {
        UISetText(GetDlgItem(g_hQEdit, QE_OPT0), "A. 正确");
        UISetText(GetDlgItem(g_hQEdit, QE_OPT1), "B. 错误");
    }
}

static void QESubmit(void) {
    int type = ComboValue(GetDlgItem(g_hQEdit, QE_TYPE)) + 1;
    int cat  = ComboValue(GetDlgItem(g_hQEdit, QE_CAT)) + 1;
    int diff = ComboValue(GetDlgItem(g_hQEdit, QE_DIFF)) + 1;
    char stem[MAX_STEM], opt[4][MAX_OPT], ans[MAX_ANS], explain[MAX_EXPLAIN], err[256];
    int i, ok;
    QEGetText(QE_STEM, stem, sizeof(stem));
    for (i = 0; i < 4; ++i) QEGetText(QE_OPT0 + i, opt[i], sizeof(opt[i]));
    QEGetText(QE_ANS, ans, sizeof(ans));
    QEGetText(QE_EXPLAIN, explain, sizeof(explain));
    err[0] = '\0';
    if (g_qEditId == 0) {
        int newId = QuestionAdd(type, cat, diff, stem, opt[0], opt[1], opt[2], opt[3],
                                ans, explain, err, sizeof(err));
        ok = (newId > 0);
    } else {
        ok = QuestionModify(g_qEditId, type, cat, diff, stem, opt[0], opt[1], opt[2], opt[3],
                            ans, explain, err, sizeof(err));
    }
    if (!ok) {
        UIMsgBox(g_hQEdit, err[0] ? err : "保存失败，请检查输入。", "输入有误",
                 MB_OK | MB_ICONWARNING);
        return;
    }
    g_qEditDone = 1;
    DestroyWindow(g_hQEdit);
}

static LRESULT CALLBACK QEProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc = {0, 0, UIS(QE_W), UIS(56)};
        HGDIOBJ old;
        LPCWSTR t;
        FillRect(hdc, &rc, g_ui.hBrHeader);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, UI_RGB_CYAN);
        old = SelectObject(hdc, g_ui.hFontTitle);
        t = U8(g_qEditId == 0 ? "录入新题目" : "修改题目");
        TextOutW(hdc, UIS(24), UIS(12), t, (int)wcslen(t));
        SelectObject(hdc, old);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DRAWITEM:
        UIDrawCyberButton((DRAWITEMSTRUCT *)lp);
        return TRUE;
    case WM_CTLCOLORSTATIC:
        SetTextColor((HDC)wp, UI_RGB_TEXT);
        SetBkMode((HDC)wp, TRANSPARENT);
        return (LRESULT)g_ui.hBrBg;
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        SetTextColor((HDC)wp, UI_RGB_TEXT);
        SetBkColor((HDC)wp, UI_RGB_CARD);
        return (LRESULT)g_ui.hBrCard;
    case WM_COMMAND: {
        int id = LOWORD(wp);
        if (id == QE_TYPE && HIWORD(wp) == CBN_SELCHANGE) {
            QESetMode(ComboValue(GetDlgItem(hwnd, QE_TYPE)));
            return 0;
        }
        if (id == QE_OK || id == IDOK) { QESubmit(); return 0; }
        if (id == QE_CANCEL || id == IDCANCEL) { g_qEditDone = -1; DestroyWindow(hwnd); return 0; }
        return 0;
    }
    case WM_CLOSE:
        g_qEditDone = -1;
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        g_hQEdit = NULL;
        return 0;
    default:
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
}

static int UIRunQuestionEdit(int id) {
    WNDCLASSEXW wc;
    HINSTANCE inst = (HINSTANCE)GetModuleHandleW(NULL);
    MSG msg;
    RECT pr, wr;
    int x, y;
    Question *q = (id > 0) ? FindQuestionById(id) : NULL;
    const char *types[] = {"单选", "多选", "判断"};
    const char *cats[]  = {"水", "大气", "土壤", "生态", "垃圾分类", "碳中和"};
    const char *diffs[] = {"简单", "中等", "困难"};
    int i;

    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = QEProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = g_ui.hBrBg;
    wc.lpszClassName = L"EnvQuizQEdit";
    RegisterClassExW(&wc);

    GetWindowRect(g_ui.hwndMain, &pr);
    wr.left = 0; wr.top = 0; wr.right = UIS(QE_W); wr.bottom = UIS(QE_H);
    AdjustWindowRectEx(&wr, WS_CAPTION | WS_SYSMENU, FALSE, 0);
    x = pr.left + (pr.right - pr.left - (wr.right - wr.left)) / 2;
    if (x < 0) x = 0;
    y = pr.top + (pr.bottom - pr.top - (wr.bottom - wr.top)) / 2;
    if (y < 0) y = 0;

    g_qEditId = id;
    g_qEditDone = 0;
    g_hQEdit = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_CONTROLPARENT, L"EnvQuizQEdit",
                               U8(id == 0 ? "录入新题目" : "修改题目"),
                               WS_CAPTION | WS_SYSMENU, x, y, UIS(QE_W), UIS(QE_H),
                               g_ui.hwndMain, NULL, inst, NULL);
    if (g_hQEdit == NULL) return 0;
    UISetDarkTheme(g_hQEdit);

    UIMakeLabel(g_hQEdit, 3300, "题型", 24, 72, 80, 24, 0);
    UIMakeCombo(g_hQEdit, QE_TYPE, 24, 96, 160, 32);
    UIAddComboItems(GetDlgItem(g_hQEdit, QE_TYPE), types, 3);
    UIMakeLabel(g_hQEdit, 3301, "类别", 216, 72, 80, 24, 0);
    UIMakeCombo(g_hQEdit, QE_CAT, 216, 96, 170, 32);
    UIAddComboItems(GetDlgItem(g_hQEdit, QE_CAT), cats, 6);
    UIMakeLabel(g_hQEdit, 3302, "难度", 418, 72, 80, 24, 0);
    UIMakeCombo(g_hQEdit, QE_DIFF, 418, 96, 170, 32);
    UIAddComboItems(GetDlgItem(g_hQEdit, QE_DIFF), diffs, 3);

    UIMakeLabel(g_hQEdit, 3303, "题干", 24, 142, 100, 22, 0);
    UIMakeEdit(g_hQEdit, QE_STEM, "", 24, 164, 564, 56, ES_MULTILINE | ES_AUTOVSCROLL);
    for (i = 0; i < 4; ++i) {
        UIMakeLabel(g_hQEdit, 3310 + i, "", 24, 232 + i * 42, 34, 26, 0);
        UISetText(GetDlgItem(g_hQEdit, 3310 + i), U8F("%c.", 'A' + i));
        UIMakeEdit(g_hQEdit, QE_OPT0 + i, "", 64, 230 + i * 42, 524, 32, 0);
    }
    UIMakeLabel(g_hQEdit, 3315, "标准答案（单选 A-D；多选如 ABC；判断 A/B）", 24, 404, 560, 22, 0);
    UIMakeEdit(g_hQEdit, QE_ANS, "", 24, 428, 180, 32, 0);
    UIMakeLabel(g_hQEdit, 3316, "答案解析", 24, 470, 100, 22, 0);
    UIMakeEdit(g_hQEdit, QE_EXPLAIN, "", 24, 494, 564, 52, ES_MULTILINE | ES_AUTOVSCROLL);
    UIMakeButton(g_hQEdit, QE_OK, "保存题目", 384, 554, 100, 36, BS_DEFPUSHBUTTON);
    UIMakeButton(g_hQEdit, QE_CANCEL, "取消", 498, 554, 90, 36, 0);

    if (q != NULL) {
        SendMessageW(GetDlgItem(g_hQEdit, QE_TYPE), CB_SETCURSEL, q->type - 1, 0);
        SendMessageW(GetDlgItem(g_hQEdit, QE_CAT), CB_SETCURSEL, q->category - 1, 0);
        SendMessageW(GetDlgItem(g_hQEdit, QE_DIFF), CB_SETCURSEL, q->difficulty - 1, 0);
        UISetText(GetDlgItem(g_hQEdit, QE_STEM), q->stem);
        for (i = 0; i < 4; ++i) UISetText(GetDlgItem(g_hQEdit, QE_OPT0 + i), q->opt[i]);
        UISetText(GetDlgItem(g_hQEdit, QE_ANS), q->answer);
        UISetText(GetDlgItem(g_hQEdit, QE_EXPLAIN), q->explain);
        QESetMode(q->type);
    } else {
        SendMessageW(GetDlgItem(g_hQEdit, QE_TYPE), CB_SETCURSEL, 0, 0);
        SendMessageW(GetDlgItem(g_hQEdit, QE_CAT), CB_SETCURSEL, 0, 0);
        SendMessageW(GetDlgItem(g_hQEdit, QE_DIFF), CB_SETCURSEL, 0, 0);
    }
    EnableWindow(g_ui.hwndMain, FALSE);
    ShowWindow(g_hQEdit, SW_SHOW);
    UpdateWindow(g_hQEdit);
    while (g_qEditDone == 0 && GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(g_hQEdit, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    EnableWindow(g_ui.hwndMain, TRUE);
    return (g_qEditDone == 1) ? 1 : 0;
}

/* 【报告代码③ 题库维护与答案规范化】GUI 题库面板消息处理：查询、录入、修改、删除 */
int UIHandleQuestionsMsg(HWND panel, UINT msg, WPARAM wp, LPARAM lp) {
    int id = LOWORD(wp);
    (void)panel; (void)lp;
    if (msg != WM_COMMAND) return 0;
    if (id == Q_QUERY || id == Q_ALL) {
        if (id == Q_ALL) {
            SendMessageW(GetDlgItem(panel, Q_TYPE), CB_SETCURSEL, 0, 0);
            SendMessageW(GetDlgItem(panel, Q_CAT), CB_SETCURSEL, 0, 0);
            SendMessageW(GetDlgItem(panel, Q_DIFF), CB_SETCURSEL, 0, 0);
        }
        UIRefreshQuestionsView();
        return 1;
    }
    if (id == Q_ADD) {
        if (UIRunQuestionEdit(0)) {
            UIRefreshQuestionsView();
            UISetStatus(U8F("录入成功，当前题库共 %d 题。", CountQuestionsBy(0, 0, 0)));
        }
        return 1;
    }
    if (id == Q_MOD || id == Q_DEL) {
        int row = UIGetListViewSelected(GetDlgItem(panel, Q_LIST));
        if (row < 0) {
            UIMsgBox(panel, "请先在列表中选择一道题目。", "提示", MB_OK | MB_ICONINFORMATION);
            return 1;
        }
        {
            char buf[32];
            LVITEMW item;
            int qid;
            memset(&item, 0, sizeof(item));
            item.mask = LVCF_TEXT;
            item.iItem = row;
            item.iSubItem = 0;
            item.pszText = (LPWSTR)U8("");
            item.cchTextMax = 32;
            SendMessageW(GetDlgItem(panel, Q_LIST), LVM_GETITEMTEXTW, row, (LPARAM)&item);
            SafeCopy(buf, ToUtf8(item.pszText), sizeof(buf));
            qid = atoi(buf);
            if (qid <= 0) return 1;
            if (id == Q_MOD) {
                if (UIRunQuestionEdit(qid)) {
                    UIRefreshQuestionsView();
                    UISetStatus(U8F("题号 %d 已修改并保存。", qid));
                }
            } else {
                char err[256];
                if (MessageBoxW(panel, U8FW("确定要删除题号 %d 吗？此操作不可撤销。", qid),
                                U8("删除题目"), MB_YESNO | MB_ICONWARNING) == IDYES) {
                    if (QuestionDelete(qid, err, sizeof(err))) {
                        UIRefreshQuestionsView();
                        UISetStatus(U8F("已删除题号 %d。", qid));
                    } else {
                        UIMsgBox(panel, err, "删除失败", MB_OK | MB_ICONWARNING);
                    }
                }
            }
        }
        return 1;
    }
    return 0;
}

/* ================= 用户管理 ================= */
/* 【报告代码⑥ 注册登录与用户管理】GUI 用户管理面板与重置密码弹窗 */
#define U_TITLE   (ID_USER_BASE + 1)
#define U_LIST    (ID_USER_BASE + 2)
#define U_DEL     (ID_USER_BASE + 3)
#define U_PWD     (ID_USER_BASE + 4)
#define U_REFRESH (ID_USER_BASE + 5)
#define U_SUMMARY (ID_USER_BASE + 6)

static HWND g_userPanel = NULL;

/* ---------- 重置密码模态窗口 ---------- */
#define PW_EDIT   (ID_QEDIT_BASE + 30)
#define PW_OK     (ID_QEDIT_BASE + 31)
#define PW_CANCEL (ID_QEDIT_BASE + 32)
#define PW_W      420
#define PW_H      190
static HWND g_hPwd = NULL;
static int  g_pwdDone = 0;
static char g_pwdTarget[MAX_ID];

static LRESULT CALLBACK PwdProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_DRAWITEM:
        UIDrawCyberButton((DRAWITEMSTRUCT *)lp);
        return TRUE;
    case WM_CTLCOLORSTATIC:
        SetTextColor((HDC)wp, UI_RGB_TEXT);
        SetBkMode((HDC)wp, TRANSPARENT);
        return (LRESULT)g_ui.hBrBg;
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        SetTextColor((HDC)wp, UI_RGB_TEXT);
        SetBkColor((HDC)wp, UI_RGB_CARD);
        return (LRESULT)g_ui.hBrCard;
    case WM_COMMAND: {
        int id = LOWORD(wp);
        if (id == PW_OK || id == IDOK) {
            WCHAR w[128];
            char pwd[MAX_PWD], err[256];
            GetWindowTextW(GetDlgItem(hwnd, PW_EDIT), w, 128);
            SafeCopy(pwd, ToUtf8(w), sizeof(pwd));
            err[0] = '\0';
            if (AuthResetPassword(g_pwdTarget, pwd, err, sizeof(err))) {
                g_pwdDone = 1;
                DestroyWindow(hwnd);
            } else {
                UIMsgBox(hwnd, err[0] ? err : "重置失败。", "提示", MB_OK | MB_ICONWARNING);
            }
            return 0;
        }
        if (id == PW_CANCEL || id == IDCANCEL) { g_pwdDone = -1; DestroyWindow(hwnd); return 0; }
        return 0;
    }
    case WM_CLOSE: g_pwdDone = -1; DestroyWindow(hwnd); return 0;
    case WM_DESTROY: g_hPwd = NULL; return 0;
    default: return DefWindowProcW(hwnd, msg, wp, lp);
    }
}

static int UIRunPasswordEdit(const char *id) {
    WNDCLASSEXW wc;
    HINSTANCE inst = (HINSTANCE)GetModuleHandleW(NULL);
    MSG msg;
    RECT pr, wr;
    int x, y;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = PwdProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = g_ui.hBrBg;
    wc.lpszClassName = L"EnvQuizPwd";
    RegisterClassExW(&wc);
    SafeCopy(g_pwdTarget, id, sizeof(g_pwdTarget));
    GetWindowRect(g_ui.hwndMain, &pr);
    wr.left = 0; wr.top = 0; wr.right = UIS(PW_W); wr.bottom = UIS(PW_H);
    AdjustWindowRectEx(&wr, WS_CAPTION | WS_SYSMENU, FALSE, 0);
    x = pr.left + (pr.right - pr.left - (wr.right - wr.left)) / 2;
    y = pr.top + (pr.bottom - pr.top - (wr.bottom - wr.top)) / 2;
    g_pwdDone = 0;
    g_hPwd = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_CONTROLPARENT, L"EnvQuizPwd", U8("重置密码"),
                             WS_CAPTION | WS_SYSMENU, x, y, UIS(PW_W), UIS(PW_H),
                             g_ui.hwndMain, NULL, inst, NULL);
    if (g_hPwd == NULL) return 0;
    UISetDarkTheme(g_hPwd);
    UIMakeLabel(g_hPwd, 3400, U8F("为选手 %s 设置新密码：", id), 24, 24, 370, 28, 0);
    UIMakeEdit(g_hPwd, PW_EDIT, "", 24, 62, 370, 34, ES_PASSWORD);
    UIMakeButton(g_hPwd, PW_OK, "确定", 24, 118, 174, 38, BS_DEFPUSHBUTTON);
    UIMakeButton(g_hPwd, PW_CANCEL, "取消", 220, 118, 174, 38, 0);
    EnableWindow(g_ui.hwndMain, FALSE);
    ShowWindow(g_hPwd, SW_SHOW);
    UpdateWindow(g_hPwd);
    SetFocus(GetDlgItem(g_hPwd, PW_EDIT));
    while (g_pwdDone == 0 && GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(g_hPwd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    EnableWindow(g_ui.hwndMain, TRUE);
    return (g_pwdDone == 1) ? 1 : 0;
}

void UIRefreshUsersView(void) {
    HWND lv = GetDlgItem(g_userPanel, U_LIST);
    int i;
    UIClearListView(lv);
    for (i = 0; i < g_userCount; ++i) {
        char c0[16];
        const char *cols[5];
        sprintf(c0, "%d", i + 1);
        cols[0] = c0;
        cols[1] = g_users[i].id;
        cols[2] = g_users[i].name;
        cols[3] = g_users[i].group;
        cols[4] = (g_users[i].role == ROLE_ADMIN) ? "管理员" : "选手";
        UIAddListViewRow(lv, i, cols, 5);
    }
    UISetText(GetDlgItem(g_userPanel, U_SUMMARY),
              U8F("当前共 %d 个账号（管理员账号不可删除）。", g_userCount));
}

void UIInitUsersPanel(HWND panel) {
    const char *headers[] = {"序号", "学号 / 编号", "姓名", "组别 / 班级", "身份"};
    const int widths[]    = {80, 220, 200, 220, 164};
    g_userPanel = panel;
    UIMakeLabel(panel, U_TITLE, "用户管理", 32, 20, 400, 36, 0);
    SendMessageW(GetDlgItem(panel, U_TITLE), WM_SETFONT, (WPARAM)g_ui.hFontTitle, TRUE);
    UIMakeListView(panel, U_LIST, 32, 68, 884, 418, headers, widths, 5);
    UIMakeButton(panel, U_DEL, "删除选手", 32, 506, 140, 40, 0);
    UIMakeButton(panel, U_PWD, "重置密码", 188, 506, 140, 40, 0);
    UIMakeButton(panel, U_REFRESH, "刷新", 812, 506, 104, 40, 0);
    UIMakeLabel(panel, U_SUMMARY, "", 32, 562, 884, 30, 0);
}

static int GetSelectedUserId(HWND panel, char *id, int size) {
    int row = UIGetListViewSelected(GetDlgItem(panel, U_LIST));
    LVITEMW item;
    if (row < 0) {
        UIMsgBox(panel, "请先在列表中选择一个用户。", "提示", MB_OK | MB_ICONINFORMATION);
        return 0;
    }
    memset(&item, 0, sizeof(item));
    item.mask = LVCF_TEXT;
    item.iItem = row;
    item.iSubItem = 1;
    item.pszText = (LPWSTR)U8("");
    item.cchTextMax = 64;
    SendMessageW(GetDlgItem(panel, U_LIST), LVM_GETITEMTEXTW, row, (LPARAM)&item);
    SafeCopy(id, ToUtf8(item.pszText), size);
    return id[0] != '\0';
}

/* 【报告代码⑥ 注册登录与用户管理】GUI 用户管理消息处理：删除选手、重置密码 */
int UIHandleUsersMsg(HWND panel, UINT msg, WPARAM wp, LPARAM lp) {
    int id = LOWORD(wp);
    (void)lp;
    if (msg != WM_COMMAND) return 0;
    if (id == U_REFRESH) { UIRefreshUsersView(); return 1; }
    if (id == U_DEL) {
        char uid[MAX_ID], err[256];
        if (!GetSelectedUserId(panel, uid, sizeof(uid))) return 1;
        if (MessageBoxW(panel, U8FW("确定要删除选手 %s 及其错题记录吗？", uid),
                        U8("删除选手"), MB_YESNO | MB_ICONWARNING) == IDYES) {
            err[0] = '\0';
            if (AuthDeletePlayer(uid, err, sizeof(err))) {
                UIRefreshUsersView();
                UISetStatus(U8F("已删除选手 %s 及其错题记录。", uid));
            } else {
                UIMsgBox(panel, err, "无法删除", MB_OK | MB_ICONWARNING);
            }
        }
        return 1;
    }
    if (id == U_PWD) {
        char uid[MAX_ID];
        if (!GetSelectedUserId(panel, uid, sizeof(uid))) return 1;
        if (UIRunPasswordEdit(uid)) {
            UIRefreshUsersView();
            UISetStatus(U8F("已重置选手 %s 的密码。", uid));
        }
        return 1;
    }
    return 0;
}

/* ================= 历史成绩与 CSV 导出 ================= */
/* 【报告代码⑦ 排行榜统计】后台历史成绩筛选、均分统计与 CSV 导出 */
#define H_TITLE   (ID_HIST_BASE + 1)
#define H_FLABEL  (ID_HIST_BASE + 2)
#define H_FILTER  (ID_HIST_BASE + 3)
#define H_QUERY   (ID_HIST_BASE + 4)
#define H_ALL     (ID_HIST_BASE + 5)
#define H_EXPORT  (ID_HIST_BASE + 6)
#define H_LIST    (ID_HIST_BASE + 7)
#define H_SUMMARY (ID_HIST_BASE + 8)

static HWND g_histPanel = NULL;

static void UIRefreshHistoryFiltered(void) {
    char key[MAX_NAME];
    WCHAR w[128];
    HWND lv = GetDlgItem(g_histPanel, H_LIST);
    int i, cnt = 0;
    double sumScore = 0, sumAcc = 0;
    int sumTime = 0;
    char buf[512];
    GetWindowTextW(GetDlgItem(g_histPanel, H_FILTER), w, 128);
    SafeCopy(key, ToUtf8(w), sizeof(key));
    UIClearListView(lv);
    for (i = 0; i < g_scoreCount; ++i) {
        const char *cols[9];
        char c4[24], c5[24], c6[24], c7[24], timeBuf[32] = "未知时间";
        struct tm *tmInfo;
        if (key[0] != '\0' && strcmp(g_scores[i].id, key) != 0 &&
            strcmp(g_scores[i].group, key) != 0) continue;
        tmInfo = localtime(&g_scores[i].submitTime);
        if (tmInfo) strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M", tmInfo);
        sprintf(c4, "%.2f", g_scores[i].totalScore);
        sprintf(c5, "%d/%d", g_scores[i].rightCount, g_scores[i].totalCount);
        sprintf(c6, "%.1f%%", g_scores[i].accuracy);
        sprintf(c7, "%d 秒", g_scores[i].totalUsedSec);
        cols[0] = g_scores[i].matchId;
        cols[1] = g_scores[i].id;
        cols[2] = g_scores[i].name;
        cols[3] = g_scores[i].group;
        cols[4] = c4; cols[5] = c5; cols[6] = c6; cols[7] = c7;
        cols[8] = timeBuf;
        UIAddListViewRow(lv, cnt++, cols, 9);
        sumScore += g_scores[i].totalScore;
        sumAcc   += g_scores[i].accuracy;
        sumTime  += g_scores[i].totalUsedSec;
    }
    if (cnt == 0) {
        UISetText(GetDlgItem(g_histPanel, H_SUMMARY), "没有符合条件的成绩记录。");
    } else {
        sprintf(buf, "共 %d 条记录   |   平均总分 %.2f   |   平均答对率 %.1f%%   |   平均用时 %.1f 秒",
                cnt, sumScore / cnt, sumAcc / cnt, (double)sumTime / cnt);
        UISetText(GetDlgItem(g_histPanel, H_SUMMARY), buf);
    }
}

void UIRefreshHistoryView(void) {
    UISetText(GetDlgItem(g_histPanel, H_FILTER), "");
    UIRefreshHistoryFiltered();
}

void UIInitHistoryPanel(HWND panel) {
    const char *headers[] = {"场次编号", "学号", "姓名", "组别", "总分", "答对", "答对率", "用时", "提交时间"};
    const int widths[]    = {100, 100, 90, 110, 80, 90, 80, 80, 154};
    g_histPanel = panel;
    UIMakeLabel(panel, H_TITLE, "历史竞赛记录", 32, 20, 260, 36, 0);
    SendMessageW(GetDlgItem(panel, H_TITLE), WM_SETFONT, (WPARAM)g_ui.hFontTitle, TRUE);
    UIMakeLabel(panel, H_FLABEL, "按学号/组别筛选：", 310, 28, 150, 28, 0);
    UIMakeEdit(panel, H_FILTER, "", 464, 24, 180, 32, 0);
    UIMakeButton(panel, H_QUERY, "查询", 656, 22, 78, 36, 0);
    UIMakeButton(panel, H_ALL, "全部", 740, 22, 78, 36, 0);
    UIMakeButton(panel, H_EXPORT, "导出 CSV", 826, 22, 90, 36, 0);
    UIMakeListView(panel, H_LIST, 32, 72, 884, 408, headers, widths, 9);
    UIMakeLabel(panel, H_SUMMARY, "", 32, 498, 884, 50, 0);
}

int UIHandleHistoryMsg(HWND panel, UINT msg, WPARAM wp, LPARAM lp) {
    int id = LOWORD(wp);
    (void)panel; (void)lp;
    if (msg != WM_COMMAND) return 0;
    if (id == H_QUERY) { UIRefreshHistoryFiltered(); return 1; }
    if (id == H_ALL) { UISetText(GetDlgItem(panel, H_FILTER), ""); UIRefreshHistoryFiltered(); return 1; }
    if (id == H_EXPORT) {
        int n = ExportCSVFile();
        if (n < 0) UIMsgBox(panel, "导出失败：无法创建 data/scores_export.csv", "导出失败", MB_OK | MB_ICONERROR);
        else if (n == 0) UIMsgBox(panel, "暂无成绩可导出。", "提示", MB_OK | MB_ICONINFORMATION);
        else {
            UISetStatus(U8F("已导出 %d 条成绩到 data/scores_export.csv", n));
            UIMsgBox(panel, U8F("已成功导出 %d 条成绩到 data/scores_export.csv（UTF-8 BOM，可直接用 Excel 打开）。", n),
                     "导出成功", MB_OK | MB_ICONINFORMATION);
        }
        return 1;
    }
    return 0;
}

/* ================= 系统设置 ================= */
/* 【报告代码④ 后台菜单与限时设置】GUI 系统设置面板：每题限时（10~120 秒）校验与保存 */
#define T_TITLE   (ID_SET_BASE + 1)
#define T_LIMIT   (ID_SET_BASE + 2)
#define T_SAVE    (ID_SET_BASE + 3)
#define T_EXPORT  (ID_SET_BASE + 4)
#define T_INFO    (ID_SET_BASE + 5)

static HWND g_setPanel = NULL;

void UIRefreshSettingsView(void) {
    UISetText(GetDlgItem(g_setPanel, T_LIMIT), U8F("%d", g_timeLimit));
}

void UIInitSettingsPanel(HWND panel) {
    g_setPanel = panel;
    UIMakeLabel(panel, T_TITLE, "系统设置", 32, 24, 300, 36, 0);
    SendMessageW(GetDlgItem(panel, T_TITLE), WM_SETFONT, (WPARAM)g_ui.hFontTitle, TRUE);
    UIMakeLabel(panel, ID_SET_BASE + 10, "每题限时（秒，10~120）：", 32, 100, 240, 30, 0);
    UIMakeEdit(panel, T_LIMIT, "20", 280, 96, 140, 34, ES_NUMBER);
    UIMakeButton(panel, T_SAVE, "保存设置", 440, 94, 140, 38, 0);
    UIMakeButton(panel, T_EXPORT, "导出成绩 CSV", 32, 166, 180, 40, 0);
    UIMakeEdit(panel, T_INFO,
        "数据文件说明\n\n"
        "本系统与控制台版本共用同一份 data 目录数据：\n"
        "  data/users.dat       用户与密码\n"
        "  data/questions.dat   题库（单链表有序存储）\n"
        "  data/scores.dat      成绩记录\n"
        "  data/wrongbook.dat   错题本\n"
        "  data/scores_export.csv  成绩导出文件\n\n"
        "计时与计分规则\n\n"
        "  · 组卷按题型与难度分层抽取，并尽量均衡六大环境类别。\n"
        "  · 单选基础分 10，多选 15，判断 5；难度系数 1.0 / 1.5 / 2.0。\n"
        "  · 答对加满分，答错扣一半，不答或超时 0 分，总分下限为 0。\n"
        "  · 每题倒计时结束自动提交，设置在本页修改后下次答题生效。\n\n"
        "提示：控制台版本 env_quiz_console.exe 与图形界面版可交替使用，数据实时互通。",
        32, 236, 884, 372, ES_MULTILINE | ES_READONLY | ES_WANTRETURN | ES_AUTOVSCROLL);
}

int UIHandleSettingsMsg(HWND panel, UINT msg, WPARAM wp, LPARAM lp) {
    int id = LOWORD(wp);
    (void)lp;
    if (msg != WM_COMMAND) return 0;
    if (id == T_SAVE) {
        WCHAR w[32];
        int v;
        GetWindowTextW(GetDlgItem(panel, T_LIMIT), w, 32);
        v = _wtoi(w);
        if (v < 10 || v > 120) {
            UIMsgBox(panel, "请输入 10~120 之间的整数秒数。", "输入有误", MB_OK | MB_ICONWARNING);
            return 1;
        }
        g_timeLimit = v;
        UISetStatus(U8F("已设置每题限时为 %d 秒（下次答题生效）。", g_timeLimit));
        UIMsgBox(panel, U8F("已设置每题限时为 %d 秒，下次答题生效。", g_timeLimit),
                 "保存成功", MB_OK | MB_ICONINFORMATION);
        return 1;
    }
    if (id == T_EXPORT) {
        int n = ExportCSVFile();
        if (n < 0) UIMsgBox(panel, "导出失败：无法创建 data/scores_export.csv", "导出失败", MB_OK | MB_ICONERROR);
        else if (n == 0) UIMsgBox(panel, "暂无成绩可导出。", "提示", MB_OK | MB_ICONINFORMATION);
        else {
            UISetStatus(U8F("已导出 %d 条成绩到 data/scores_export.csv", n));
            UIMsgBox(panel, U8F("已成功导出 %d 条成绩到 data/scores_export.csv。", n),
                     "导出成功", MB_OK | MB_ICONINFORMATION);
        }
        return 1;
    }
    return 0;
}
