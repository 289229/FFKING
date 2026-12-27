/* ui_util.c —— Win32 图形界面公共工具函数（纯 C） */
#include "ui_util.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#define U8_SLOTS 32
#define U8_CAP    2048

static WCHAR g_u8buf[U8_SLOTS][U8_CAP];
static int   g_u8idx = 0;
static char  g_narrow[U8_SLOTS][1024];
static int   g_narrowIdx = 0;

const WCHAR *U8(const char *s) {
    WCHAR *dst;
    int n;
    if (s == NULL) return L"";
    dst = g_u8buf[g_u8idx];
    g_u8idx = (g_u8idx + 1) % U8_SLOTS;
    n = MultiByteToWideChar(CP_UTF8, 0, s, -1, dst, U8_CAP);
    if (n <= 0) dst[0] = L'\0';
    else dst[n - 1] = L'\0';
    return dst;
}

static char g_fmtbuf[U8_SLOTS][1024];
static int  g_fmtidx = 0;

const char *U8F(const char *fmt, ...) {
    char *dst = g_fmtbuf[g_fmtidx];
    va_list ap;
    g_fmtidx = (g_fmtidx + 1) % U8_SLOTS;
    va_start(ap, fmt);
    vsnprintf(dst, 1024, fmt, ap);
    va_end(ap);
    return dst;
}

const WCHAR *U8FW(const char *fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    return U8(buf);
}

const char *ToUtf8(const WCHAR *s) {
    char *dst;
    int n;
    if (s == NULL) return "";
    dst = g_narrow[g_narrowIdx];
    g_narrowIdx = (g_narrowIdx + 1) % U8_SLOTS;
    n = WideCharToMultiByte(CP_UTF8, 0, s, -1, dst, 1024, NULL, NULL);
    if (n <= 0) dst[0] = '\0';
    else dst[n - 1] = '\0';
    return dst;
}

void UISetText(HWND h, const char *text) {
    if (h != NULL) SetWindowTextW(h, U8(text));
}

void UIMsgBox(HWND h, const char *text, const char *title, UINT flags) {
    MessageBoxW(h, U8(text), U8(title), flags);
}

HFONT UIFont(int pt, int bold) {
    HDC hdc = GetDC(NULL);
    int px = -MulDiv(UIS(pt), GetDeviceCaps(hdc, LOGPIXELSY), 72);
    ReleaseDC(NULL, hdc);
    return CreateFontW(px, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL,
                       0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                       CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                       DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei UI");
}

/* 让系统标准控件（编辑框/下拉框/列表/表头）使用浅色主题 */
void UISetDarkTheme(HWND hwnd) {
    typedef HRESULT (WINAPI *SetWindowThemeFn)(HWND, LPCWSTR, LPCWSTR);
    static HMODULE hUx = NULL;
    static SetWindowThemeFn fn = NULL;
    if (hwnd == NULL) return;
    if (hUx == NULL) {
        hUx = LoadLibraryW(L"uxtheme.dll");
        if (hUx != NULL) fn = (SetWindowThemeFn)GetProcAddress(hUx, "SetWindowTheme");
    }
    if (fn != NULL) fn(hwnd, L"Explorer", NULL);
}

/* 纯色霓虹线条（水平/垂直/斜向，带粗细） */
void UIDrawGradientLine(HDC hdc, int x1, int y1, int x2, int y2,
                        COLORREF c1, COLORREF c2, int thickness) {
    int dx = abs(x2 - x1), dy = abs(y2 - y1);
    int steps = (dx > dy) ? dx : dy;
    int i, t;
    (void)c2;
    if (steps <= 0) return;
    if (thickness < 1) thickness = 1;
    for (i = 0; i <= steps; ++i) {
        for (t = 0; t < thickness; ++t) {
            if (dx >= dy) {
                int x = x1 + (x2 >= x1 ? i : -i);
                int y = y1 + (y2 >= y1 ? t : -t);
                SetPixelV(hdc, x, y, c1);
            } else {
                int x = x1 + (x1 >= x2 ? t : -t);
                int y = y1 + (y2 >= y1 ? i : -i);
                SetPixelV(hdc, x, y, c1);
            }
        }
    }
}

/* 自绘霓虹按钮 */
void UIDrawCyberButton(DRAWITEMSTRUCT *ds) {
    HDC hdc = ds->hDC;
    RECT rc = ds->rcItem;
    int disabled = (ds->itemState & ODS_DISABLED) != 0;
    int pressed  = (ds->itemState & ODS_SELECTED) != 0;
    int hot      = (ds->itemState & ODS_HOTLIGHT) != 0;
    int isDefault = (GetWindowLongPtrW(ds->hwndItem, GWLP_USERDATA) != 0);
    WCHAR label[128];
    COLORREF g1 = UI_RGB_CYAN, g2 = UI_RGB_MAGENTA;
    COLORREF fill = UI_RGB_CARD;
    COLORREF fg = UI_RGB_TEXT;
    HBRUSH brush;

    GetWindowTextW(ds->hwndItem, label, 128);
    if (wcsstr(label, L"清空") != NULL || wcsstr(label, L"删除") != NULL) {
        g1 = UI_RGB_DANGER;
        g2 = UI_RGB_MAGENTA;
        fg = UI_RGB_DANGER;
    } else if (isDefault || hot) {
        g1 = UI_RGB_MAGENTA;
        g2 = UI_RGB_PURPLE;
    }

    if (disabled) {
        fill = UI_RGB_PANEL;
        fg = UI_RGB_MUTED;
        g1 = g2 = UI_RGB_MUTED;
    } else if (pressed) {
        fill = UI_RGB_HEADER;
        fg = UI_RGB_CYAN;
    } else if (hot) {
        fill = UI_RGB_PANEL;
    }

    /* 深色底 + 四边渐变霓虹描边 */
    brush = CreateSolidBrush(fill);
    FillRect(hdc, &rc, brush);
    DeleteObject(brush);
    UIDrawGradientLine(hdc, rc.left, rc.top, rc.right - 1, rc.top, g1, g2, 2);
    UIDrawGradientLine(hdc, rc.right - 1, rc.top, rc.right - 1, rc.bottom - 1, g2, g1, 2);
    UIDrawGradientLine(hdc, rc.left, rc.bottom - 1, rc.right - 1, rc.bottom - 1, g2, g1, 2);
    UIDrawGradientLine(hdc, rc.left, rc.top, rc.left, rc.bottom - 1, g1, g2, 2);
    if (!disabled) {
        UIDrawGradientLine(hdc, rc.left + 3, rc.top + 3, rc.right - 3, rc.top + 3,
                           UI_RGB_CYAN, UI_RGB_MAGENTA, 1);
    }

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, fg);
    SelectObject(hdc, g_ui.hFontBold != NULL ? g_ui.hFontBold : GetStockObject(DEFAULT_GUI_FONT));
    rc.left += 4; rc.right -= 4;
    DrawTextW(hdc, label, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

HWND UIMakeControl(HWND parent, const char *cls, const char *text, DWORD style,
                   int x, int y, int w, int h, int id) {
    HINSTANCE inst = (HINSTANCE)GetWindowLongPtrW(parent, GWLP_HINSTANCE);
    HWND hwnd = CreateWindowExW(0, U8(cls), U8(text), style,
                                UIS(x), UIS(y), UIS(w), UIS(h),
                                parent, (HMENU)(INT_PTR)id, inst, NULL);
    if (hwnd != NULL) {
        if (g_ui.hFont != NULL) SendMessageW(hwnd, WM_SETFONT, (WPARAM)g_ui.hFont, TRUE);
        UISetDarkTheme(hwnd);
    }
    return hwnd;
}

HWND UIMakeButton(HWND parent, int id, const char *text,
                  int x, int y, int w, int h, DWORD extra) {
    HWND hwnd = UIMakeControl(parent, "BUTTON", text,
                              WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                              x, y, w, h, id);
    if (hwnd != NULL) {
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)((extra & BS_DEFPUSHBUTTON) ? 1 : 0));
    }
    return hwnd;
}

HWND UIMakeLabel(HWND parent, int id, const char *text,
                 int x, int y, int w, int h, DWORD extra) {
    return UIMakeControl(parent, "STATIC", text,
                         WS_CHILD | WS_VISIBLE | SS_LEFT | extra,
                         x, y, w, h, id);
}

HWND UIMakeEdit(HWND parent, int id, const char *text,
                int x, int y, int w, int h, DWORD extra) {
    /* 多行编辑框不设置 ES_AUTOHSCROLL，否则文本不会自动换行而横向溢出控件 */
    DWORD style = WS_CHILD | WS_VISIBLE | WS_BORDER | extra;
    if ((extra & ES_MULTILINE) == 0) style |= ES_AUTOHSCROLL;
    return UIMakeControl(parent, "EDIT", text, style,
                         x, y, w, h, id);
}

HWND UIMakeCombo(HWND parent, int id, int x, int y, int w, int h) {
    return UIMakeControl(parent, "COMBOBOX", "",
                         WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
                         x, y, w, h, id);
}

void UIAddComboItems(HWND combo, const char *items[], int count) {
    int i;
    if (combo == NULL) return;
    for (i = 0; i < count; ++i) {
        SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)U8(items[i]));
    }
    if (count > 0) SendMessageW(combo, CB_SETCURSEL, 0, 0);
}

void UISetFontRecursive(HWND parent, HFONT font) {
    HWND child = GetWindow(parent, GW_CHILD);
    while (child != NULL) {
        SendMessageW(child, WM_SETFONT, (WPARAM)font, TRUE);
        child = GetWindow(child, GW_HWNDNEXT);
    }
}

void UIAddListViewColumn(HWND lv, int index, const char *name, int width);

HWND UIMakeListView(HWND parent, int id, int x, int y, int w, int h,
                    const char *headers[], const int widths[], int count) {
    HWND lv = UIMakeControl(parent, "SysListView32", "",
                            WS_CHILD | WS_VISIBLE | WS_BORDER |
                            LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | LVS_NOSORTHEADER,
                            x, y, w, h, id);
    if (lv == NULL) return NULL;
    ListView_SetExtendedListViewStyle(lv, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
    ListView_SetBkColor(lv, UI_RGB_CARD);
    ListView_SetTextBkColor(lv, UI_RGB_CARD);
    ListView_SetTextColor(lv, UI_RGB_TEXT);
    UISetDarkTheme(ListView_GetHeader(lv));
    UIClearListView(lv);
    if (headers != NULL && widths != NULL) {
        int i;
        for (i = 0; i < count; ++i) UIAddListViewColumn(lv, i, headers[i], widths[i]);
    }
    return lv;
}

void UIAddListViewColumn(HWND lv, int index, const char *name, int width) {
    LVCOLUMNW col;
    memset(&col, 0, sizeof(col));
    col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
    col.cx = UIS(width);
    col.iSubItem = index;
    col.pszText = (LPWSTR)U8(name);
    ListView_InsertColumn(lv, index, &col);
}

void UIClearListView(HWND lv) {
    if (lv != NULL) ListView_DeleteAllItems(lv);
}

void UIAddListViewRow(HWND lv, int index, const char *cols[], int count) {
    LVITEMW item;
    int i;
    if (lv == NULL) return;
    memset(&item, 0, sizeof(item));
    item.mask = LVCF_TEXT;
    item.iItem = index;
    item.iSubItem = 0;
    item.pszText = (LPWSTR)U8(cols[0]);
    ListView_InsertItem(lv, &item);
    for (i = 0; i < count; ++i) {
        ListView_SetItemText(lv, index, i, (LPWSTR)U8(cols[i]));
    }
}

int UIGetListViewSelected(HWND lv) {
    if (lv == NULL) return -1;
    return (int)SendMessageW(lv, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED);
}

void UISetStatus(const char *text) {
    if (g_ui.hwndStatus != NULL) UISetText(g_ui.hwndStatus, text);
}

/* 【报告代码① 总体架构与接口设计】视图切换：显示目标面板、刷新导航与数据 */
void UIShowView(int view) {
    int i;
    if (view < 0 || view >= VIEW_COUNT) return;
    g_ui.activeView = view;
    for (i = 0; i < VIEW_COUNT; ++i) {
        if (g_ui.hwndPanel[i] != NULL) {
            ShowWindow(g_ui.hwndPanel[i], i == view ? SW_SHOW : SW_HIDE);
        }
    }
    UIUpdateNav();
    if (view != VIEW_EXAM) DataReload();
    UIRefreshView(view);
}

/* 【报告代码④ 后台菜单与限时设置】GUI 后台导航菜单按管理员权限显示（VIEW_QUESTIONS 及之后） */
void UIUpdateNav(void) {
    int i;
    for (i = 0; i < VIEW_COUNT; ++i) {
        if (g_ui.hwndNav[i] != NULL) {
            int adminOnly = (i >= VIEW_QUESTIONS);
            int enabled = g_ui.loggedIn && (!adminOnly || g_ui.currentUser.role == ROLE_ADMIN);
            ShowWindow(g_ui.hwndNav[i], enabled ? SW_SHOW : SW_HIDE);
            InvalidateRect(g_ui.hwndNav[i], NULL, TRUE);
        }
    }
}

void UIRefreshView(int view) {
    switch (view) {
    case VIEW_EXAM:      UIRefreshExamView();      break;
    case VIEW_RANK:      UIRefreshRankView();      break;
    case VIEW_WRONG:     UIRefreshWrongView();     break;
    case VIEW_SCORE:     UIRefreshScoreView();     break;
    case VIEW_QBANK:     UIRefreshQBankView();     break;
    case VIEW_QUESTIONS: UIRefreshQuestionsView(); break;
    case VIEW_USERS:     UIRefreshUsersView();     break;
    case VIEW_HISTORY:   UIRefreshHistoryView();   break;
    case VIEW_SETTINGS:  UIRefreshSettingsView();  break;
    default: break;
    }
}

void UIEnterMain(void) {
    g_ui.loggedIn = 1;
    if (g_ui.hwndUserLabel != NULL) {
        UISetText(g_ui.hwndUserLabel,
                  U8F("%s（%s | %s）· %s",
                      g_ui.currentUser.name, g_ui.currentUser.id, g_ui.currentUser.group,
                      g_ui.currentUser.role == ROLE_ADMIN ? "管理员" : "选手"));
    }
    UIUpdateNav();
    ShowWindow(g_ui.hwndMain, SW_SHOW);
    UpdateWindow(g_ui.hwndMain);
    UISetStatus("已登录，请选择左侧功能导航。");
    UIShowView(VIEW_EXAM);
}
