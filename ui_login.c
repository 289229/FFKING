/* ui_login.c —— Win32 登录与选手注册窗口（纯 C） */
#include "ui_util.h"
#include "auth.h"
#include <string.h>
#include <wchar.h>

#define L_ID        (ID_LOGIN_BASE + 1)
#define L_PWD       (ID_LOGIN_BASE + 2)
#define L_BTN_LOGIN (ID_LOGIN_BASE + 3)
#define L_TO_REG    (ID_LOGIN_BASE + 5)
#define R_ID        (ID_LOGIN_BASE + 6)
#define R_NAME      (ID_LOGIN_BASE + 7)
#define R_GROUP     (ID_LOGIN_BASE + 8)
#define R_PWD       (ID_LOGIN_BASE + 9)
#define R_PWD2      (ID_LOGIN_BASE + 10)
#define L_BTN_REG   (ID_LOGIN_BASE + 11)
#define L_BACK      (ID_LOGIN_BASE + 12)
#define L_ERR       (ID_LOGIN_BASE + 13)
#define L_TAB_LOGIN (ID_LOGIN_BASE + 14)
#define L_TAB_REG   (ID_LOGIN_BASE + 15)

#define LOGIN_W 520
#define LOGIN_H 540

static HWND g_hLogin = NULL;
static int  g_loginResult = 0;   /* 0 进行中，1 成功，-1 取消 */
static int  g_loginMode = 0;     /* 0 登录，1 注册 */
static COLORREF g_errColor = UI_RGB_DANGER;

static void GetEditText(HWND h, char *buf, int size) {
    WCHAR w[256];
    w[0] = L'\0';
    if (h != NULL) GetWindowTextW(h, w, 256);
    SafeCopy(buf, ToUtf8(w), size);
}

static void SetMode(int mode) {
    int loginCtls[] = {L_ID, L_PWD, L_BTN_LOGIN, L_TO_REG};
    int regCtls[]   = {R_ID, R_NAME, R_GROUP, R_PWD, R_PWD2, L_BTN_REG, L_BACK};
    int i;
    HWND c;
    g_loginMode = mode;

    /* 标签与编辑框成对显示：通过控件 ID 直接取窗口句柄 */
    for (i = 0; i < (int)(sizeof(loginCtls) / sizeof(loginCtls[0])); ++i) {
        HWND c = GetDlgItem(g_hLogin, loginCtls[i]);
        if (c) ShowWindow(c, mode == 0 ? SW_SHOW : SW_HIDE);
    }
    for (i = 0; i < (int)(sizeof(regCtls) / sizeof(regCtls[0])); ++i) {
        HWND c = GetDlgItem(g_hLogin, regCtls[i]);
        if (c) ShowWindow(c, mode == 1 ? SW_SHOW : SW_HIDE);
    }
    /* 字段标签：ID 3000+ 为登录标签，3100+ 为注册标签 */
    for (i = 0; i < 2; ++i) {
        c = GetDlgItem(g_hLogin, 3000 + i);
        if (c) ShowWindow(c, mode == 0 ? SW_SHOW : SW_HIDE);
    }
    for (i = 0; i < 5; ++i) {
        c = GetDlgItem(g_hLogin, 3100 + i);
        if (c) ShowWindow(c, mode == 1 ? SW_SHOW : SW_HIDE);
    }
    SendMessageW(GetDlgItem(g_hLogin, mode == 0 ? L_BTN_LOGIN : L_BTN_REG),
                 BM_SETSTYLE, BS_DEFPUSHBUTTON, TRUE);
    SendMessageW(GetDlgItem(g_hLogin, mode == 0 ? L_BTN_REG : L_BTN_LOGIN),
                 BM_SETSTYLE, BS_PUSHBUTTON, TRUE);
    InvalidateRect(g_hLogin, NULL, TRUE);
    UISetText(GetDlgItem(g_hLogin, L_ERR), "");
    SetFocus(GetDlgItem(g_hLogin, mode == 0 ? L_ID : R_ID));
}

static void ShowError(const char *msg, int ok) {
    HWND h = GetDlgItem(g_hLogin, L_ERR);
    UISetText(h, msg);
    g_errColor = ok ? UI_RGB_CYAN : UI_RGB_DANGER;
    InvalidateRect(h, NULL, TRUE);
}

/* 【报告代码⑥ 注册登录与用户管理】GUI 登录与注册提交处理，调用 AuthLogin / AuthRegister */
static void DoLogin(void) {
    char id[MAX_ID], pwd[MAX_PWD];
    User u;
    int role;
    GetEditText(GetDlgItem(g_hLogin, L_ID), id, sizeof(id));
    GetEditText(GetDlgItem(g_hLogin, L_PWD), pwd, sizeof(pwd));
    if (id[0] == '\0' || pwd[0] == '\0') {
        ShowError("请输入学号/编号和密码。", 0);
        return;
    }
    role = AuthLogin(id, pwd, &u);
    if (role < 0) {
        ShowError("学号或密码错误，请重新输入。", 0);
        SetFocus(GetDlgItem(g_hLogin, L_PWD));
        return;
    }
    g_ui.currentUser = u;
    g_loginResult = 1;
    DestroyWindow(g_hLogin);
}

static void DoRegister(void) {
    char id[MAX_ID], name[MAX_NAME], group[MAX_GROUP], pwd[MAX_PWD], pwd2[MAX_PWD], err[256];
    GetEditText(GetDlgItem(g_hLogin, R_ID), id, sizeof(id));
    GetEditText(GetDlgItem(g_hLogin, R_NAME), name, sizeof(name));
    GetEditText(GetDlgItem(g_hLogin, R_GROUP), group, sizeof(group));
    GetEditText(GetDlgItem(g_hLogin, R_PWD), pwd, sizeof(pwd));
    GetEditText(GetDlgItem(g_hLogin, R_PWD2), pwd2, sizeof(pwd2));
    if (strcmp(pwd, pwd2) != 0) {
        ShowError("两次输入的密码不一致。", 0);
        return;
    }
    err[0] = '\0';
    if (AuthRegister(id, name, group, pwd, err, sizeof(err))) {
        UISetText(GetDlgItem(g_hLogin, L_ID), id);
        UISetText(GetDlgItem(g_hLogin, L_PWD), "");
        SetMode(0);
        ShowError("注册成功！请使用刚注册的学号登录。", 1);
    } else {
        ShowError(err[0] ? err : "注册失败，请检查输入。", 0);
    }
}

static LRESULT CALLBACK LoginProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc = {0, 0, UIS(LOGIN_W), UIS(96)};
        HGDIOBJ oldFont;
        FillRect(hdc, &rc, g_ui.hBrHeader);
        UIDrawGradientLine(hdc, 0, UIS(93), UIS(LOGIN_W) - 1, UIS(93),
                           UI_RGB_CYAN, UI_RGB_MAGENTA, 3);
        UIDrawGradientLine(hdc, 0, 0, 0, UIS(95), UI_RGB_MAGENTA, UI_RGB_CYAN, 6);
        oldFont = SelectObject(hdc, g_ui.hFontTitle);
        SetTextColor(hdc, UI_RGB_CYAN);
        SetBkMode(hdc, TRANSPARENT);
        {
            LPCWSTR t1 = U8("环境知识问答竞赛系统");
            TextOutW(hdc, UIS(40), UIS(22), t1, (int)wcslen(t1));
            SelectObject(hdc, g_ui.hFontSmall);
            SetTextColor(hdc, UI_RGB_MUTED);
            {
                LPCWSTR t2 = U8("Win32 图形界面版  ·  纯 C 语言 + 数据结构课程设计");
                TextOutW(hdc, UIS(40), UIS(60), t2, (int)wcslen(t2));
            }
        }
        SelectObject(hdc, oldFont);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DRAWITEM: {
        DRAWITEMSTRUCT *ds = (DRAWITEMSTRUCT *)lp;
        int id = (int)ds->CtlID;
        int active = (id == L_TAB_LOGIN && g_loginMode == 0) ||
                     (id == L_TAB_REG && g_loginMode == 1);
        if (id != L_TAB_LOGIN && id != L_TAB_REG) {
            UIDrawCyberButton(ds);
            return TRUE;
        }
        FillRect(ds->hDC, &ds->rcItem, active ? g_ui.hBrCard : g_ui.hBrHeader);
        if (active) {
            UIDrawGradientLine(ds->hDC, ds->rcItem.left, ds->rcItem.top,
                               ds->rcItem.right - 1, ds->rcItem.top,
                               UI_RGB_CYAN, UI_RGB_MAGENTA, 2);
            UIDrawGradientLine(ds->hDC, ds->rcItem.left, ds->rcItem.bottom - 1,
                               ds->rcItem.right - 1, ds->rcItem.bottom - 1,
                               UI_RGB_MAGENTA, UI_RGB_PURPLE, 2);
        }
        SetBkMode(ds->hDC, TRANSPARENT);
        SetTextColor(ds->hDC, active ? UI_RGB_CYAN : UI_RGB_MUTED);
        SelectObject(ds->hDC, g_ui.hFontBold);
        DrawTextW(ds->hDC, id == L_TAB_LOGIN ? U8("账号登录") : U8("选手注册"),
                  -1, &ds->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        return TRUE;
    }
    case WM_CTLCOLORSTATIC: {
        HWND h = (HWND)lp;
        if (h == GetDlgItem(hwnd, L_ERR)) {
            SetTextColor((HDC)wp, g_errColor);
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
        if (id == L_TAB_LOGIN) { SetMode(0); return 0; }
        if (id == L_TAB_REG)   { SetMode(1); return 0; }
        if (id == L_TO_REG)    { SetMode(1); return 0; }
        if (id == L_BACK)      { SetMode(0); return 0; }
        if (id == L_BTN_LOGIN || (id == IDOK && g_loginMode == 0)) { DoLogin(); return 0; }
        if (id == L_BTN_REG   || (id == IDOK && g_loginMode == 1)) { DoRegister(); return 0; }
        if (id == IDCANCEL) { g_loginResult = -1; DestroyWindow(hwnd); return 0; }
        return 0;
    }
    case WM_CLOSE:
        g_loginResult = -1;
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        g_hLogin = NULL;
        return 0;
    default:
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
}

void UICloseLogin(void) {
    if (g_hLogin != NULL) {
        g_loginResult = -1;
        DestroyWindow(g_hLogin);
    }
}

/* 【报告代码⑥ 注册登录与用户管理】GUI 登录/注册模态窗口构造与消息循环 */
int UIRunLogin(void) {
    WNDCLASSEXW wc;
    HINSTANCE inst = (HINSTANCE)GetModuleHandleW(NULL);
    MSG msg;
    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    RECT wr;
    int x, y;

    if (g_ui.hwndMain != NULL) EnableWindow(g_ui.hwndMain, FALSE);
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = LoginProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = g_ui.hBrBg;
    wc.lpszClassName = L"EnvQuizLogin";
    RegisterClassExW(&wc);

    wr.left = 0; wr.top = 0; wr.right = UIS(LOGIN_W); wr.bottom = UIS(LOGIN_H);
    AdjustWindowRectEx(&wr, WS_CAPTION | WS_SYSMENU, FALSE, 0);
    x = (screenW - (wr.right - wr.left)) / 2;
    y = (screenH - (wr.bottom - wr.top)) / 2;

    g_loginResult = 0;
    g_loginMode = 0;
    g_errColor = UI_RGB_DANGER;
    g_hLogin = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_CONTROLPARENT, L"EnvQuizLogin",
                               U8("登录 / 注册"),
                               WS_CAPTION | WS_SYSMENU,
                               x, y, UIS(LOGIN_W), UIS(LOGIN_H),
                               NULL, NULL, inst, NULL);
    if (g_hLogin == NULL) return 0;
    UISetDarkTheme(g_hLogin);

    /* 顶部模式切换 */
    UIMakeControl(g_hLogin, "BUTTON", "账号登录", BS_OWNERDRAW | WS_CHILD | WS_VISIBLE,
                  40, 116, 208, 40, L_TAB_LOGIN);
    UIMakeControl(g_hLogin, "BUTTON", "选手注册", BS_OWNERDRAW | WS_CHILD | WS_VISIBLE,
                  272, 116, 208, 40, L_TAB_REG);

    /* 登录模式字段 */
    UIMakeLabel(g_hLogin, 3000, "学号 / 编号", 40, 178, 440, 22, 0);
    UIMakeEdit(g_hLogin, L_ID, "", 40, 202, 440, 34, 0);
    UIMakeLabel(g_hLogin, 3001, "密码", 40, 252, 440, 22, 0);
    UIMakeEdit(g_hLogin, L_PWD, "", 40, 276, 440, 34, ES_PASSWORD);
    UIMakeButton(g_hLogin, L_BTN_LOGIN, "登  录", 40, 330, 208, 42, BS_DEFPUSHBUTTON);
    UIMakeButton(g_hLogin, L_TO_REG, "没有账号？选手注册", 272, 330, 208, 42, 0);

    /* 注册模式字段 */
    UIMakeLabel(g_hLogin, 3100, "学号 / 编号", 40, 170, 440, 20, 0);
    UIMakeEdit(g_hLogin, R_ID, "", 40, 190, 440, 32, 0);
    UIMakeLabel(g_hLogin, 3101, "姓名", 40, 228, 440, 20, 0);
    UIMakeEdit(g_hLogin, R_NAME, "", 40, 248, 440, 32, 0);
    UIMakeLabel(g_hLogin, 3102, "组别 / 班级", 40, 286, 440, 20, 0);
    UIMakeEdit(g_hLogin, R_GROUP, "", 40, 306, 440, 32, 0);
    UIMakeLabel(g_hLogin, 3103, "密码", 40, 344, 440, 20, 0);
    UIMakeEdit(g_hLogin, R_PWD, "", 40, 364, 440, 32, ES_PASSWORD);
    UIMakeLabel(g_hLogin, 3104, "确认密码", 40, 402, 440, 20, 0);
    UIMakeEdit(g_hLogin, R_PWD2, "", 40, 422, 440, 32, ES_PASSWORD);
    UIMakeButton(g_hLogin, L_BTN_REG, "注  册", 40, 468, 208, 40, 0);
    UIMakeButton(g_hLogin, L_BACK, "返回登录", 272, 468, 208, 40, 0);

    UIMakeLabel(g_hLogin, L_ERR, "", 40, 514, 440, 22, 0);
    UISetFontRecursive(g_hLogin, g_ui.hFontBold);
    SendMessageW(GetDlgItem(g_hLogin, L_TAB_LOGIN), WM_SETFONT, (WPARAM)g_ui.hFontBold, TRUE);
    SendMessageW(GetDlgItem(g_hLogin, L_TAB_REG), WM_SETFONT, (WPARAM)g_ui.hFontBold, TRUE);
    SendMessageW(GetDlgItem(g_hLogin, L_ERR), WM_SETFONT, (WPARAM)g_ui.hFont, TRUE);
    SetMode(0);
    ShowWindow(g_hLogin, SW_SHOW);
    UpdateWindow(g_hLogin);

    while (g_loginResult == 0 && GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(g_hLogin, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    if (g_ui.hwndMain != NULL) EnableWindow(g_ui.hwndMain, TRUE);
    return (g_loginResult == 1) ? 1 : 0;
}
