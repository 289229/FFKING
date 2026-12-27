/* ui_main.c —— Win32 图形界面主窗口与消息调度（纯 C，替代原控制台 main.c） */
#include "ui_util.h"
#include <string.h>
#include <wchar.h>

#define ID_USER_LABEL 1098

typedef int (*ViewHandler)(HWND, UINT, WPARAM, LPARAM);

/* 【报告代码① 总体架构与接口设计】GUI 表现层视图处理表与入口消息调度 */
static ViewHandler g_handlers[VIEW_COUNT] = {
    UIHandleExamMsg, UIHandleRankMsg, UIHandleWrongMsg, UIHandleScoreMsg, UIHandleQBankMsg,
    UIHandleQuestionsMsg, UIHandleUsersMsg, UIHandleHistoryMsg, UIHandleSettingsMsg
};

/* 【报告代码④ 后台菜单与限时设置】GUI 左侧导航菜单项（后四项仅管理员可见） */
static const char *g_navText[VIEW_COUNT] = {
    "开始竞赛", "实时排行榜", "错题回顾", "个人成绩", "题库",
    "题库管理", "用户管理", "历史成绩", "系统设置"
};

AppState g_ui;

static LRESULT CALLBACK PanelProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_ERASEBKGND) {
        RECT rc;
        GetClientRect(hwnd, &rc);
        FillRect((HDC)wp, &rc, g_ui.hBrBg);
        return 1;
    }
    if (msg == WM_COMMAND || msg == WM_NOTIFY || msg == WM_TIMER || msg == WM_KEYDOWN ||
        msg == WM_DRAWITEM || msg == WM_MEASUREITEM ||
        msg == WM_CTLCOLORSTATIC || msg == WM_CTLCOLOREDIT ||
        msg == WM_CTLCOLORLISTBOX || msg == WM_CTLCOLORBTN) {
        if (g_ui.hwndMain != NULL) return SendMessageW(g_ui.hwndMain, msg, wp, lp);
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void RegisterPanelClass(HINSTANCE inst) {
    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = PanelProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = g_ui.hBrBg;
    wc.lpszClassName = L"EnvQuizPanel";
    RegisterClassExW(&wc);
}

static void CreatePanels(HWND hwnd) {
    int i;
    for (i = 0; i < VIEW_COUNT; ++i) {
        g_ui.hwndPanel[i] = CreateWindowExW(0, L"EnvQuizPanel", L"",
                                            WS_CHILD | WS_VISIBLE,
                                            UIS(CONTENT_X), UIS(CONTENT_Y), UIS(CONTENT_W), UIS(CONTENT_H),
                                            hwnd, NULL, (HINSTANCE)GetModuleHandleW(NULL), NULL);
    }
    UIInitExamPanel(g_ui.hwndPanel[VIEW_EXAM]);
    UIInitRankPanel(g_ui.hwndPanel[VIEW_RANK]);
    UIInitWrongPanel(g_ui.hwndPanel[VIEW_WRONG]);
    UIInitScorePanel(g_ui.hwndPanel[VIEW_SCORE]);
    UIInitQBankPanel(g_ui.hwndPanel[VIEW_QBANK]);
    UIInitQuestionsPanel(g_ui.hwndPanel[VIEW_QUESTIONS]);
    UIInitUsersPanel(g_ui.hwndPanel[VIEW_USERS]);
    UIInitHistoryPanel(g_ui.hwndPanel[VIEW_HISTORY]);
    UIInitSettingsPanel(g_ui.hwndPanel[VIEW_SETTINGS]);
}

static LRESULT CALLBACK MainProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        LPCWSTR t1, t2;
        HGDIOBJ oldFont;

        /* 顶部标题栏 + 全宽渐变霓虹分隔线 */
        rc.left = 0; rc.top = 0; rc.right = UIS(CLIENT_W); rc.bottom = UIS(HEADER_H);
        FillRect(hdc, &rc, g_ui.hBrHeader);
        UIDrawGradientLine(hdc, 0, UIS(HEADER_H) - 3, UIS(CLIENT_W) - 1, UIS(HEADER_H) - 3,
                           UI_RGB_CYAN, UI_RGB_MAGENTA, 3);
        UIDrawGradientLine(hdc, 0, 0, 0, UIS(HEADER_H) - 1,
                           UI_RGB_MAGENTA, UI_RGB_CYAN, 6);
        SetBkMode(hdc, TRANSPARENT);
        oldFont = SelectObject(hdc, g_ui.hFontTitle);
        t1 = U8("环境知识问答竞赛系统");
        /* 轻微色差霓虹光晕 */
        SetTextColor(hdc, RGB(170, 206, 240));
        TextOutW(hdc, UIS(34), UIS(18), t1, (int)wcslen(t1));
        SetTextColor(hdc, UI_RGB_CYAN);
        TextOutW(hdc, UIS(32), UIS(18), t1, (int)wcslen(t1));
        SelectObject(hdc, g_ui.hFontSmall);
        SetTextColor(hdc, UI_RGB_MUTED);
        t2 = U8("CYBER QUIZ // Win32 图形界面版  ·  纯 C 语言 + 数据结构课程设计  ·  六大环境主题");
        TextOutW(hdc, UIS(32), UIS(56), t2, (int)wcslen(t2));

        /* 左侧导航栏 + 竖向渐变霓虹分隔线 */
        rc.left = 0; rc.top = UIS(HEADER_H); rc.right = UIS(SIDEBAR_W); rc.bottom = UIS(CLIENT_H);
        FillRect(hdc, &rc, g_ui.hBrSidebar);
        UIDrawGradientLine(hdc, UIS(SIDEBAR_W) - 2, UIS(HEADER_H),
                           UIS(SIDEBAR_W) - 2, UIS(CLIENT_H) - 1,
                           UI_RGB_CYAN, UI_RGB_PURPLE, 2);

        /* 底部状态栏 + 渐变细线 */
        rc.left = UIS(SIDEBAR_W); rc.top = UIS(CLIENT_H) - UIS(34);
        rc.right = UIS(CLIENT_W); rc.bottom = UIS(CLIENT_H);
        FillRect(hdc, &rc, g_ui.hBrCard);
        UIDrawGradientLine(hdc, UIS(SIDEBAR_W), UIS(CLIENT_H) - UIS(34),
                           UIS(CLIENT_W) - 1, UIS(CLIENT_H) - UIS(34),
                           UI_RGB_PURPLE, UI_RGB_CYAN, 2);

        SelectObject(hdc, oldFont);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DRAWITEM: {
        DRAWITEMSTRUCT *ds = (DRAWITEMSTRUCT *)lp;
        int id = (int)ds->CtlID;
        if (id >= ID_NAV_BASE && id < ID_NAV_BASE + VIEW_COUNT) {
            int idx = id - ID_NAV_BASE;
            int active = (idx == g_ui.activeView);
            RECT accent = ds->rcItem;
            FillRect(ds->hDC, &ds->rcItem,
                     (ds->itemState & ODS_HOTLIGHT) ? g_ui.hBrCard : g_ui.hBrSidebar);
            if (active) {
                RECT glow = ds->rcItem;
                UIDrawGradientLine(ds->hDC, accent.left, accent.top,
                                   accent.left, accent.bottom - 1,
                                   UI_RGB_CYAN, UI_RGB_MAGENTA, 5);
                glow.left += 5; glow.right = glow.left + 2;
                FillRect(ds->hDC, &glow, g_ui.hBrCard);
            }
            SetBkMode(ds->hDC, TRANSPARENT);
            SetTextColor(ds->hDC, active ? UI_RGB_CYAN : UI_RGB_MUTED);
            SelectObject(ds->hDC, active ? g_ui.hFontBold : g_ui.hFont);
            ds->rcItem.left += 22;
            DrawTextW(ds->hDC, U8(g_navText[idx]), -1, &ds->rcItem,
                      DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            return TRUE;
        }
        UIDrawCyberButton(ds);
        return TRUE;
    }
    case WM_CTLCOLORSTATIC: {
        HWND h = (HWND)lp;
        if (h == g_ui.hwndUserLabel) {
            SetTextColor((HDC)wp, UI_RGB_CYAN);
            SetBkMode((HDC)wp, TRANSPARENT);
            return (LRESULT)g_ui.hBrHeader;
        }
        if (h == g_ui.hwndStatus) {
            SetTextColor((HDC)wp, UI_RGB_MUTED);
            SetBkMode((HDC)wp, TRANSPARENT);
            return (LRESULT)g_ui.hBrCard;
        }
        if (g_ui.hwndPanel[VIEW_EXAM] != NULL &&
            h == GetDlgItem(g_ui.hwndPanel[VIEW_EXAM], ID_EXAM_BASE + 12)) {
            SetTextColor((HDC)wp, UIExamIsUrgent() ? UI_RGB_DANGER : UI_RGB_CYAN);
            SetBkMode((HDC)wp, TRANSPARENT);
            return (LRESULT)g_ui.hBrBg;
        }
        SetTextColor((HDC)wp, UI_RGB_TEXT);
        SetBkMode((HDC)wp, TRANSPARENT);
        return (LRESULT)g_ui.hBrBg;
    }
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        SetTextColor((HDC)wp, UI_RGB_TEXT);
        SetBkColor((HDC)wp, UI_RGB_CARD);
        return (LRESULT)g_ui.hBrCard;
    case WM_COMMAND: {
        int id = LOWORD(wp);
        /* 【报告代码④ 后台菜单与限时设置】导航菜单点击与当前视图消息分发 */
        if (id >= ID_NAV_BASE && id < ID_NAV_BASE + VIEW_COUNT) {
            UIShowView(id - ID_NAV_BASE);
            return 0;
        }
        if (id == ID_LOGOUT) {
            if (MessageBoxW(hwnd, U8("确定要退出当前账号吗？"), U8("退出登录"),
                            MB_YESNO | MB_ICONQUESTION) == IDYES) {
                g_ui.loggedIn = 0;
                ShowWindow(hwnd, SW_HIDE);
                if (UIRunLogin()) UIEnterMain();
                else PostQuitMessage(0);
            }
            return 0;
        }
        if (g_ui.activeView >= 0 && g_ui.activeView < VIEW_COUNT && g_handlers[g_ui.activeView]) {
            g_handlers[g_ui.activeView](g_ui.hwndPanel[g_ui.activeView], msg, wp, lp);
        }
        return 0;
    }
    case WM_NOTIFY:
    case WM_TIMER:
        if (g_ui.activeView >= 0 && g_ui.activeView < VIEW_COUNT && g_handlers[g_ui.activeView]) {
            g_handlers[g_ui.activeView](g_ui.hwndPanel[g_ui.activeView], msg, wp, lp);
        }
        return 0;
    case WM_KEYDOWN:
        if (wp == VK_RETURN && g_ui.activeView == VIEW_EXAM) {
            UIHandleExamMsg(g_ui.hwndPanel[VIEW_EXAM], WM_COMMAND,
                            MAKEWPARAM(ID_EXAM_BASE + 19, BN_CLICKED), 0);
            return 0;
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    case WM_DESTROY: {
        int i;
        UICloseLogin();
        KillTimer(hwnd, ID_TIMER_EXAM);
        if (g_ui.hFont) DeleteObject(g_ui.hFont);
        if (g_ui.hFontBold) DeleteObject(g_ui.hFontBold);
        if (g_ui.hFontTitle) DeleteObject(g_ui.hFontTitle);
        if (g_ui.hFontBig) DeleteObject(g_ui.hFontBig);
        if (g_ui.hFontSmall) DeleteObject(g_ui.hFontSmall);
        if (g_ui.hBrBg) DeleteObject(g_ui.hBrBg);
        if (g_ui.hBrCard) DeleteObject(g_ui.hBrCard);
        if (g_ui.hBrHeader) DeleteObject(g_ui.hBrHeader);
        if (g_ui.hBrSidebar) DeleteObject(g_ui.hBrSidebar);
        if (g_ui.hBrAccent) DeleteObject(g_ui.hBrAccent);
        for (i = 0; i < VIEW_COUNT; ++i) g_ui.hwndPanel[i] = NULL;
        PostQuitMessage(0);
        return 0;
    }
    default:
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, PWSTR lpCmd, int nCmdShow) {
    WNDCLASSEXW wc;
    INITCOMMONCONTROLSEX icc;
    RECT wr;
    int screenW, screenH, x, y;
    MSG msg;
    int i;

    (void)hPrev; (void)lpCmd; (void)nCmdShow;

    memset(&g_ui, 0, sizeof(g_ui));
    g_ui.activeView = VIEW_EXAM;
    g_ui.loggedIn = 0;

    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_LISTVIEW_CLASSES | ICC_PROGRESS_CLASS | ICC_TAB_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icc);

    g_ui.hFont = UIFont(10, 0);
    g_ui.hFontBold = UIFont(10, 1);
    g_ui.hFontTitle = UIFont(18, 1);
    g_ui.hFontBig = UIFont(24, 1);
    g_ui.hFontSmall = UIFont(9, 0);
    g_ui.hBrBg = CreateSolidBrush(UI_RGB_BG);
    g_ui.hBrCard = CreateSolidBrush(UI_RGB_CARD);
    g_ui.hBrHeader = CreateSolidBrush(UI_RGB_HEADER);
    g_ui.hBrSidebar = CreateSolidBrush(UI_RGB_PANEL);
    g_ui.hBrAccent = CreateSolidBrush(UI_RGB_CYAN);

    DataInit();
    RegisterPanelClass(hInst);

    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = MainProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = g_ui.hBrBg;
    wc.lpszClassName = L"EnvQuizMain";
    RegisterClassExW(&wc);

    wr.left = 0; wr.top = 0; wr.right = UIS(CLIENT_W); wr.bottom = UIS(CLIENT_H);
    AdjustWindowRectEx(&wr, WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE, 0);
    screenW = GetSystemMetrics(SM_CXSCREEN);
    screenH = GetSystemMetrics(SM_CYSCREEN);
    x = (screenW - (wr.right - wr.left)) / 2;
    y = (screenH - (wr.bottom - wr.top)) / 2;

    g_ui.hwndMain = CreateWindowExW(0, L"EnvQuizMain", U8("环境知识问答竞赛系统 — 图形界面版"),
                                    WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                                    x, y, UIS(CLIENT_W), UIS(CLIENT_H),
                                    NULL, NULL, hInst, NULL);
    if (g_ui.hwndMain == NULL) return 1;
    UISetDarkTheme(g_ui.hwndMain);
    {
        /* 标题栏浅色模式（Win10/11 DWM） */
        typedef HRESULT (WINAPI *DwmSetAttrFn)(HWND, DWORD, const void *, UINT);
        HMODULE hDwm = LoadLibraryW(L"dwmapi.dll");
        if (hDwm != NULL) {
            DwmSetAttrFn fn = (DwmSetAttrFn)GetProcAddress(hDwm, "DwmSetWindowAttribute");
            if (fn != NULL) {
                BOOL dark = FALSE;
                fn(g_ui.hwndMain, 20, &dark, sizeof(dark));
            }
        }
    }

    g_ui.hwndUserLabel = UIMakeLabel(g_ui.hwndMain, ID_USER_LABEL, "",
                                     700, 30, 300, 28, SS_RIGHT);
    SendMessageW(g_ui.hwndUserLabel, WM_SETFONT, (WPARAM)g_ui.hFontBold, TRUE);
    UIMakeButton(g_ui.hwndMain, ID_LOGOUT, "退出登录", 1020, 26, 130, 36, 0);

    for (i = 0; i < VIEW_COUNT; ++i) {
        g_ui.hwndNav[i] = UIMakeControl(g_ui.hwndMain, "BUTTON", g_navText[i],
                                        BS_OWNERDRAW | WS_CHILD | WS_VISIBLE,
                                        12, 112 + i * 52, 208, 44, ID_NAV_BASE + i);
        SendMessageW(g_ui.hwndNav[i], WM_SETFONT, (WPARAM)g_ui.hFontBold, TRUE);
    }
    g_ui.hwndStatus = UIMakeLabel(g_ui.hwndMain, ID_LOGOUT + 2, "环境知识问答竞赛系统 · 图形界面版",
                                  CONTENT_X + 16, CLIENT_H - 26, CONTENT_W - 32, 22, 0);
    SendMessageW(g_ui.hwndStatus, WM_SETFONT, (WPARAM)g_ui.hFontSmall, TRUE);

    CreatePanels(g_ui.hwndMain);

    /* 先显示模态登录窗口，登录成功后进入主界面 */
    if (!UIRunLogin()) {
        DestroyWindow(g_ui.hwndMain);
        FreeQuestions();
        return 0;
    }
    UIEnterMain();

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(g_ui.hwndMain, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    FreeQuestions();
    return (int)msg.wParam;
}
