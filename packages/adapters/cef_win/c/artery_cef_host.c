#include "artery_cef.h"

#define ARTERY_CEF_HOST_CLASS L"ArteryCefHostWnd"

typedef UINT (WINAPI *PfnTimePeriod)(UINT);

static WNDPROC       g_cef_prev_wndproc = NULL;
static HWND          g_cef_subclassed_hwnd = NULL;
static BOOL          g_cef_host_class_ok = FALSE;
static int           g_in_pump = 0;
static DWORD         g_pump_tid = 0u;
static volatile LONG g_reentry_req = 0;
static PfnTimePeriod g_time_begin_period = NULL;
static PfnTimePeriod g_time_end_period = NULL;
static BOOL          g_winmm_loaded = FALSE;
static BOOL          g_hi_res_timer = FALSE;
static int           g_last_x = -1, g_last_y = -1, g_last_w = -1, g_last_h = -1, g_last_show = -1;

static HWND get_host_hwnd_atomic(void) {
    return (HWND)InterlockedCompareExchangePointer(
        (PVOID volatile *)&g_cef.host_hwnd, NULL, NULL);
}

static void set_hi_res_timer(BOOL enable) {
    if (enable && !g_winmm_loaded) {
        g_winmm_loaded = TRUE;
        HMODULE winmm = LoadLibraryW(L"winmm.dll");
        if (winmm) {
            g_time_begin_period = (PfnTimePeriod)(void *)GetProcAddress(winmm, "timeBeginPeriod");
            g_time_end_period = (PfnTimePeriod)(void *)GetProcAddress(winmm, "timeEndPeriod");
        }
    }
    if (enable && !g_hi_res_timer && g_time_begin_period) {
        g_time_begin_period(1u);
        g_hi_res_timer = TRUE;
    } else if (!enable && g_hi_res_timer && g_time_end_period) {
        g_time_end_period(1u);
        g_hi_res_timer = FALSE;
    }
}

static void schedule_pump_msg(HWND host) {
    if (!host || !IsWindow(host)) return;
    if (InterlockedCompareExchange(&g_cef.pump_posted, 1, 0) == 0) {
        if (!PostMessageW(host, WM_ARTERY_CEF_PUMP, 0, 0)) {
            (void)InterlockedExchange(&g_cef.pump_posted, 0);
        }
    }
}

void artery_cef_pump_now(void) {
    if (g_cef.mt_loop != 0u) return;
    if (!InterlockedCompareExchange(&g_cef.initialized, 0, 0)) return;
    if (InterlockedCompareExchange(&g_cef.shutting_down, 0, 0)) return;
    HWND host = get_host_hwnd_atomic();
    if (g_in_pump) {
        (void)InterlockedExchange(&g_reentry_req, 1);
        return;
    }
    g_pump_tid = GetCurrentThreadId();
    g_in_pump = 1;
    LARGE_INTEGER freq, t0, tnow;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t0);
    LONGLONG budget = (freq.QuadPart * 6) / 1000;
    for (int iter = 0; iter < 8; iter++) {
        if (InterlockedCompareExchange(&g_cef.shutting_down, 0, 0)) break;
        (void)InterlockedExchange(&g_reentry_req, 0);
        LONGLONG now = (LONGLONG)GetTickCount64();
        LONGLONG next_ms = InterlockedCompareExchange64(&g_cef.next_pump_ms, 0, 0);
        if (next_ms > 0 && now >= next_ms) {
            (void)InterlockedCompareExchange64(&g_cef.next_pump_ms, 0, next_ms);
        }
        (void)InterlockedExchange64(&g_cef.last_pump_ms, now);
        artery_cef_drain_deferred_closes();
        if (g_cef.fn.do_message_loop_work &&
            !InterlockedCompareExchange(&g_cef.shutting_down, 0, 0)) {
            g_cef.fn.do_message_loop_work();
        }
        if (!InterlockedCompareExchange(&g_reentry_req, 0, 0)) break;
        QueryPerformanceCounter(&tnow);
        if (tnow.QuadPart - t0.QuadPart >= budget) break;
    }
    if (InterlockedExchange(&g_reentry_req, 0) != 0) {
        schedule_pump_msg(host);
    } else if (host && IsWindow(host)) {
        LONGLONG now = (LONGLONG)GetTickCount64();
        LONGLONG next_ms = InterlockedCompareExchange64(&g_cef.next_pump_ms, 0, 0);
        if (next_ms > now) {
            LONGLONG rem = next_ms - now;
            if (rem > 33) rem = 33;
            (void)SetTimer(host, ARTERY_CEF_PUMP_TIMER, (UINT)rem, NULL);
        } else if (next_ms > 0) {
            (void)InterlockedCompareExchange64(&g_cef.next_pump_ms, 0, next_ms);
            schedule_pump_msg(host);
        }
    }
    g_in_pump = 0;
    g_pump_tid = 0u;
}

void artery_cef_schedule_pump(int64_t delay_ms) {
    if (InterlockedCompareExchange(&g_cef.shutting_down, 0, 0)) return;
    int64_t clamped = delay_ms;
    if (clamped < 0) clamped = 0;
    if (clamped > 33) clamped = 33;
    HWND host = get_host_hwnd_atomic();
    if (!host || !IsWindow(host)) return;
    if (clamped <= 4) {
        if (g_in_pump && g_pump_tid == GetCurrentThreadId()) {
            (void)InterlockedExchange(&g_reentry_req, 1);
        } else {
            schedule_pump_msg(host);
        }
        return;
    }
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
    if (earlier && !PostMessageW(host, WM_ARTERY_CEF_ARM_TIMER, (WPARAM)clamped, 0)) {
        (void)InterlockedCompareExchange64(&g_cef.next_pump_ms, 0, due);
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
        LONGLONG hb = (g_cef.visible != 0u) ? 33 : 100;
        if (now - last >= hb) return 1u;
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
        UINT delay = (wp <= 4u) ? 4u : ((wp > 33u) ? 33u : (UINT)wp);
        (void)SetTimer(hwnd, ARTERY_CEF_PUMP_TIMER, delay, NULL);
        return 0;
    }
    case WM_TIMER:
        if (wp == ARTERY_CEF_PUMP_TIMER) {
            (void)KillTimer(hwnd, ARTERY_CEF_PUMP_TIMER);
            LONGLONG now = (LONGLONG)GetTickCount64();
            LONGLONG next_ms = InterlockedCompareExchange64(&g_cef.next_pump_ms, 0, 0);
            if (next_ms > now) {
                LONGLONG rem = next_ms - now;
                if (rem > 33) rem = 33;
                (void)SetTimer(hwnd, ARTERY_CEF_PUMP_TIMER, (UINT)rem, NULL);
                return 0;
            }
            if (next_ms > 0) (void)InterlockedCompareExchange64(&g_cef.next_pump_ms, 0, next_ms);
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
    if (artery_cef_osr_enabled()) { artery_cef_osr_sync_bounds(); return; }
    HWND host = get_host_hwnd_atomic();
    HWND parent = g_cef.parent_hwnd;
    if (!host || !IsWindow(host) || !parent || !IsWindow(parent)) return;
    int w = g_cef.bounds_w;
    int h = g_cef.bounds_h;
    BOOL show = (g_cef.visible != 0u &&
                 IsWindowVisible(parent) &&
                 !IsIconic(parent) &&
                 w > 0 && h > 0) ? TRUE : FALSE;
    set_hi_res_timer(show);
    if (show) {
        POINT pt = { g_cef.bounds_x, g_cef.bounds_y };
        (void)ClientToScreen(parent, &pt);
        if (g_last_show == 1 && g_last_x == pt.x && g_last_y == pt.y &&
            g_last_w == w && g_last_h == h) {
            return;
        }
        g_last_x = pt.x; g_last_y = pt.y; g_last_w = w; g_last_h = h; g_last_show = 1;
        (void)SetWindowPos(host, NULL, pt.x, pt.y, w, h,
                           SWP_NOACTIVATE | SWP_NOZORDER | SWP_SHOWWINDOW);
    } else if (g_last_show != 0) {
        g_last_show = 0;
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
    case WM_ARTERY_CEF_OSR_WHEEL:
        artery_cef_osr_send_wheel((int32_t)(intptr_t)wp);
        return 0;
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
    BOOL no_act = (GetWindowLongPtrW(parent, GWL_EXSTYLE) & WS_EX_NOACTIVATE) != 0;
    DWORD ex = no_act ? (WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE) : WS_EX_TOOLWINDOW;
    int ox = no_act ? -16000 : 0, oy = no_act ? -16000 : 0;
    HWND host = CreateWindowExW(ex, ARTERY_CEF_HOST_CLASS, L"",
                                WS_POPUP | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
                                ox, oy, 1, 1, parent, NULL, hinst, NULL);
    if (!host) return FALSE;
    g_last_x = g_last_y = g_last_w = g_last_h = g_last_show = -1;
    (void)InterlockedExchange(&g_cef.pump_posted, 0);
    (void)InterlockedExchange(&g_reentry_req, 0);
    (void)InterlockedExchangePointer((PVOID volatile *)&g_cef.host_hwnd, host);
    g_cef_prev_wndproc = (WNDPROC)SetWindowLongPtrW(parent, GWLP_WNDPROC, (LONG_PTR)cef_parent_wndproc);
    g_cef_subclassed_hwnd = parent;
    return TRUE;
}

void artery_cef_host_destroy(void) {
    set_hi_res_timer(FALSE);
    g_last_x = g_last_y = g_last_w = g_last_h = g_last_show = -1;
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
    (void)InterlockedExchange(&g_reentry_req, 0);
    if (host && IsWindow(host)) {
        (void)KillTimer(host, ARTERY_CEF_PUMP_TIMER);
        (void)DestroyWindow(host);
    }
}
