#include "artery_cef.h"

#define ARTERY_CEF_HOST_CLASS L"ArteryCefHostWnd"

static WNDPROC g_cef_prev_wndproc = NULL;
static HWND    g_cef_subclassed_hwnd = NULL;
static BOOL    g_cef_host_class_ok = FALSE;
static int     g_in_pump = 0;

static HWND get_host_hwnd_atomic(void) {
    return (HWND)InterlockedCompareExchangePointer(
        (PVOID volatile *)&g_cef.host_hwnd, NULL, NULL);
}

static void post_reentry_pump(HWND host) {
    if (host && IsWindow(host)) {
        (void)PostMessageW(host, WM_ARTERY_CEF_ARM_TIMER, (WPARAM)1u, 0);
    }
}

void artery_cef_pump_now(void) {
    if (g_cef.mt_loop != 0u) return;
    if (!InterlockedCompareExchange(&g_cef.initialized, 0, 0)) return;
    if (InterlockedCompareExchange(&g_cef.shutting_down, 0, 0)) return;
    HWND host = get_host_hwnd_atomic();
    if (g_in_pump) {
        post_reentry_pump(host);
        return;
    }
    g_in_pump = 1;
    if (host && IsWindow(host)) (void)KillTimer(host, ARTERY_CEF_PUMP_TIMER);
    (void)InterlockedExchange64(&g_cef.next_pump_ms, 0);
    (void)InterlockedExchange64(&g_cef.last_pump_ms, (LONGLONG)GetTickCount64());
    artery_cef_drain_deferred_closes();
    if (g_cef.fn.do_message_loop_work &&
        !InterlockedCompareExchange(&g_cef.shutting_down, 0, 0)) {
        g_cef.fn.do_message_loop_work();
    }
    g_in_pump = 0;
}

void artery_cef_schedule_pump(int64_t delay_ms) {
    if (InterlockedCompareExchange(&g_cef.shutting_down, 0, 0)) return;
    int64_t clamped = delay_ms;
    if (clamped < 0) clamped = 0;
    if (clamped > 120) clamped = 120;
    LONGLONG due = (LONGLONG)GetTickCount64() + (LONGLONG)clamped;
    int earlier = 0;
    for (;;) {
        LONGLONG cur = InterlockedCompareExchange64(&g_cef.next_pump_ms, 0, 0);
        if (cur > 0 && cur <= due) break;
        if (InterlockedCompareExchange64(&g_cef.next_pump_ms, due, cur) == cur) {
            earlier = 1;
            break;
        }
    }
    HWND host = get_host_hwnd_atomic();
    if (!host || !IsWindow(host)) return;
    if (clamped <= 0) {
        if (InterlockedCompareExchange(&g_cef.pump_posted, 1, 0) == 0) {
            if (!PostMessageW(host, WM_ARTERY_CEF_PUMP, 0, 0)) {
                (void)InterlockedExchange(&g_cef.pump_posted, 0);
            }
        }
    } else if (earlier) {
        if (!PostMessageW(host, WM_ARTERY_CEF_ARM_TIMER, (WPARAM)clamped, 0)) {
            (void)InterlockedCompareExchange64(&g_cef.next_pump_ms, 0, due);
        }
    }
}

uint32_t artery_cef_needs_pump(void) {
    if (!InterlockedCompareExchange(&g_cef.initialized, 0, 0) || g_cef.mt_loop != 0u) return 0u;
    if (g_cef.close_pending_mask != 0u) return 1u;
    LONGLONG now = (LONGLONG)GetTickCount64();
    LONGLONG next_ms = InterlockedCompareExchange64(&g_cef.next_pump_ms, 0, 0);
    if (next_ms > 0 && now >= next_ms) return 1u;
    if (artery_cef_any_tab_alive()) {
        LONGLONG last = InterlockedCompareExchange64(&g_cef.last_pump_ms, 0, 0);
        if (now - last >= 100) return 1u;
    }
    return 0u;
}

void artery_cef_pump(void) {
    if (g_cef.mt_loop != 0u || !artery_cef_needs_pump()) return;
    artery_cef_pump_now();
}

static LRESULT CALLBACK cef_host_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;
    case WM_ARTERY_CEF_PUMP:
        (void)InterlockedExchange(&g_cef.pump_posted, 0);
        artery_cef_pump_now();
        return 0;
    case WM_ARTERY_CEF_ARM_TIMER: {
        UINT delay = (wp == 0u) ? 1u : ((wp > 120u) ? 120u : (UINT)wp);
        (void)SetTimer(hwnd, ARTERY_CEF_PUMP_TIMER, delay, NULL);
        return 0;
    }
    case WM_TIMER:
        if (wp == ARTERY_CEF_PUMP_TIMER) {
            (void)KillTimer(hwnd, ARTERY_CEF_PUMP_TIMER);
            (void)InterlockedExchange64(&g_cef.next_pump_ms, 0);
            artery_cef_pump_now();
            return 0;
        }
        break;
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void artery_cef_host_sync(void) {
    HWND host = get_host_hwnd_atomic();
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
    (void)InterlockedExchange(&g_cef.pump_posted, 0);
    (void)InterlockedExchangePointer((PVOID volatile *)&g_cef.host_hwnd, host);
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
    HWND host = (HWND)InterlockedExchangePointer((PVOID volatile *)&g_cef.host_hwnd, NULL);
    (void)InterlockedExchange(&g_cef.pump_posted, 0);
    if (host && IsWindow(host)) {
        (void)KillTimer(host, ARTERY_CEF_PUMP_TIMER);
        (void)DestroyWindow(host);
    }
}
