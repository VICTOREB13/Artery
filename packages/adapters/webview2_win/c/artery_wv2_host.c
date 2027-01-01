#include "artery_wv2.h"

#define ARTERY_WV2_HOST_CLASS L"ArteryWv2HostWnd"

static WNDPROC g_wv2_prev_wndproc = NULL;
static HWND    g_wv2_subclassed_hwnd = NULL;
static BOOL    g_wv2_host_class_ok = FALSE;

static LRESULT CALLBACK wv2_host_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_ERASEBKGND) return 1;
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void artery_wv2_host_sync(void) {
    HWND host = g_wv2.host_hwnd;
    HWND parent = g_wv2.parent_hwnd;
    if (!host || !IsWindow(host) || !parent || !IsWindow(parent)) return;
    int w = g_wv2.bounds_w;
    int h = g_wv2.bounds_h;
    BOOL show = (g_wv2.visible != 0u &&
                 IsWindowVisible(parent) &&
                 !IsIconic(parent) &&
                 w > 0 && h > 0) ? TRUE : FALSE;
    if (show) {
        POINT pt = { g_wv2.bounds_x, g_wv2.bounds_y };
        (void)ClientToScreen(parent, &pt);
        (void)SetWindowPos(host, NULL, pt.x, pt.y, w, h,
                           SWP_NOACTIVATE | SWP_NOZORDER | SWP_SHOWWINDOW);
    } else {
        (void)ShowWindow(host, SW_HIDE);
    }
}

static LRESULT CALLBACK wv2_parent_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    WNDPROC prev = g_wv2_prev_wndproc;
    switch (msg) {
    case WM_MOVE:
    case WM_SIZE:
    case WM_WINDOWPOSCHANGED:
    case WM_SHOWWINDOW:
    case WM_ACTIVATE: {
        LRESULT res = prev ? CallWindowProcW(prev, hwnd, msg, wp, lp) : DefWindowProcW(hwnd, msg, wp, lp);
        artery_wv2_host_sync();
        return res;
    }
    case WM_DESTROY:
        artery_wv2_host_destroy();
        return prev ? CallWindowProcW(prev, hwnd, msg, wp, lp) : DefWindowProcW(hwnd, msg, wp, lp);
    default:
        break;
    }
    return prev ? CallWindowProcW(prev, hwnd, msg, wp, lp) : DefWindowProcW(hwnd, msg, wp, lp);
}

BOOL artery_wv2_host_init(HWND parent) {
    if (!parent || !IsWindow(parent)) return FALSE;
    if (g_wv2.host_hwnd && IsWindow(g_wv2.host_hwnd) && g_wv2_subclassed_hwnd == parent) {
        return TRUE;
    }
    artery_wv2_host_destroy();
    HINSTANCE hinst = GetModuleHandleW(NULL);
    if (!g_wv2_host_class_ok) {
        WNDCLASSEXW wc = {
            .cbSize = sizeof(WNDCLASSEXW),
            .style = CS_DBLCLKS,
            .lpfnWndProc = wv2_host_wndproc,
            .hInstance = hinst,
            .hbrBackground = NULL,
            .lpszClassName = ARTERY_WV2_HOST_CLASS
        };
        if (RegisterClassExW(&wc) || GetLastError() == ERROR_CLASS_ALREADY_EXISTS) {
            g_wv2_host_class_ok = TRUE;
        } else {
            return FALSE;
        }
    }
    // Owned WS_POPUP composites above Blood's WS_EX_NOREDIRECTIONBITMAP DirectComposition visual.
    BOOL no_act = (GetWindowLongPtrW(parent, GWL_EXSTYLE) & WS_EX_NOACTIVATE) != 0;
    DWORD ex = no_act ? (WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE) : WS_EX_TOOLWINDOW;
    int ox = no_act ? -16000 : 0, oy = no_act ? -16000 : 0;
    HWND host = CreateWindowExW(ex, ARTERY_WV2_HOST_CLASS, L"",
                                WS_POPUP | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
                                ox, oy, 1, 1, parent, NULL, hinst, NULL);
    if (!host) return FALSE;
    g_wv2.host_hwnd = host;
    g_wv2_prev_wndproc = (WNDPROC)SetWindowLongPtrW(parent, GWLP_WNDPROC, (LONG_PTR)wv2_parent_wndproc);
    g_wv2_subclassed_hwnd = parent;
    return TRUE;
}

void artery_wv2_host_destroy(void) {
    if (g_wv2_subclassed_hwnd && IsWindow(g_wv2_subclassed_hwnd) && g_wv2_prev_wndproc) {
        WNDPROC cur = (WNDPROC)GetWindowLongPtrW(g_wv2_subclassed_hwnd, GWLP_WNDPROC);
        if (cur == wv2_parent_wndproc) {
            (void)SetWindowLongPtrW(g_wv2_subclassed_hwnd, GWLP_WNDPROC, (LONG_PTR)g_wv2_prev_wndproc);
        }
    }
    g_wv2_prev_wndproc = NULL;
    g_wv2_subclassed_hwnd = NULL;
    if (g_wv2.host_hwnd && IsWindow(g_wv2.host_hwnd)) {
        (void)DestroyWindow(g_wv2.host_hwnd);
    }
    g_wv2.host_hwnd = NULL;
}
