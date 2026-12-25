#include "artery_cef.h"

#define ARTERY_CEF_HOST_CLASS L"ArteryCefHostWnd"

static WNDPROC g_cef_prev_wndproc = NULL;
static HWND    g_cef_subclassed_hwnd = NULL;
static BOOL    g_cef_host_class_ok = FALSE;

static LRESULT CALLBACK cef_host_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_ERASEBKGND) return 1;
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void artery_cef_host_sync(void) {
    HWND host = g_cef.host_hwnd;
    HWND parent = g_cef.parent_hwnd;
    if (!host || !IsWindow(host) || !parent || !IsWindow(parent)) return;
    int w = g_cef.bounds_w;
    int h = g_cef.bounds_h;
    BOOL show = (g_cef.visible != 0u &&
                 IsWindowVisible(parent) &&
                 !IsIconic(parent) &&
                 w > 0 && h > 0) ? TRUE : FALSE;
    if (show) {
        POINT pt = { g_cef.bounds_x, g_cef.bounds_y };
        (void)ClientToScreen(parent, &pt);
        (void)SetWindowPos(host, NULL, pt.x, pt.y, w, h,
                           SWP_NOACTIVATE | SWP_NOZORDER | SWP_SHOWWINDOW);
    } else {
        (void)ShowWindow(host, SW_HIDE);
    }
}

static LRESULT CALLBACK cef_parent_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    WNDPROC prev = g_cef_prev_wndproc;
    switch (msg) {
    case WM_MOVE:
    case WM_SIZE:
    case WM_WINDOWPOSCHANGED:
    case WM_SHOWWINDOW:
    case WM_ACTIVATE: {
        LRESULT res = prev ? CallWindowProcW(prev, hwnd, msg, wp, lp) : DefWindowProcW(hwnd, msg, wp, lp);
        artery_cef_host_sync();
        return res;
    }
    case WM_DESTROY:
        artery_cef_host_destroy();
        return prev ? CallWindowProcW(prev, hwnd, msg, wp, lp) : DefWindowProcW(hwnd, msg, wp, lp);
    default:
        break;
    }
    return prev ? CallWindowProcW(prev, hwnd, msg, wp, lp) : DefWindowProcW(hwnd, msg, wp, lp);
}

BOOL artery_cef_host_init(HWND parent) {
    if (!parent || !IsWindow(parent)) return FALSE;
    if (g_cef.host_hwnd && IsWindow(g_cef.host_hwnd) && g_cef_subclassed_hwnd == parent) {
        return TRUE;
    }
    artery_cef_host_destroy();
    HINSTANCE hinst = GetModuleHandleW(NULL);
    if (!g_cef_host_class_ok) {
        WNDCLASSEXW wc = {
            .cbSize = sizeof(WNDCLASSEXW),
            .style = CS_DBLCLKS,
            .lpfnWndProc = cef_host_wndproc,
            .hInstance = hinst,
            .hbrBackground = NULL,
            .lpszClassName = ARTERY_CEF_HOST_CLASS
        };
        if (RegisterClassExW(&wc) || GetLastError() == ERROR_CLASS_ALREADY_EXISTS) {
            g_cef_host_class_ok = TRUE;
        } else {
            return FALSE;
        }
    }
    // Owned WS_POPUP composites above Blood's WS_EX_NOREDIRECTIONBITMAP DirectComposition visual.
    HWND host = CreateWindowExW(WS_EX_TOOLWINDOW, ARTERY_CEF_HOST_CLASS, L"",
                                WS_POPUP | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
                                0, 0, 1, 1, parent, NULL, hinst, NULL);
    if (!host) return FALSE;
    g_cef.host_hwnd = host;
    g_cef_prev_wndproc = (WNDPROC)SetWindowLongPtrW(parent, GWLP_WNDPROC, (LONG_PTR)cef_parent_wndproc);
    g_cef_subclassed_hwnd = parent;
    return TRUE;
}

void artery_cef_host_destroy(void) {
    if (g_cef_subclassed_hwnd && IsWindow(g_cef_subclassed_hwnd) && g_cef_prev_wndproc) {
        WNDPROC cur = (WNDPROC)GetWindowLongPtrW(g_cef_subclassed_hwnd, GWLP_WNDPROC);
        if (cur == cef_parent_wndproc) {
            (void)SetWindowLongPtrW(g_cef_subclassed_hwnd, GWLP_WNDPROC, (LONG_PTR)g_cef_prev_wndproc);
        }
    }
    g_cef_prev_wndproc = NULL;
    g_cef_subclassed_hwnd = NULL;
    if (g_cef.host_hwnd && IsWindow(g_cef.host_hwnd)) {
        (void)DestroyWindow(g_cef.host_hwnd);
    }
    g_cef.host_hwnd = NULL;
}
