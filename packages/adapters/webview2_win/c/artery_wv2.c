#include "artery_wv2.h"
#include <string.h>

ArteryWv2State g_wv2 = {
    .evt_lock = SRWLOCK_INIT
};

static LRESULT CALLBACK container_wndproc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    switch (msg) {
    case WM_SIZE:
        if (g_wv2.controller) {
            RECT r = { 0, 0, (LONG)LOWORD(lparam), (LONG)HIWORD(lparam) };
            (void)ICoreWebView2Controller_put_Bounds(g_wv2.controller, r);
        }
        return 0;
    case WM_WINDOWPOSCHANGED:
        if (g_wv2.controller) {
            (void)ICoreWebView2Controller_NotifyParentWindowPositionChanged(g_wv2.controller);
        }
        break;
    case WM_ERASEBKGND:
        return 1;
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

void artery_wv2_apply_bounds_and_visibility(void) {
    if (g_wv2.child_hwnd) {
        (void)MoveWindow(g_wv2.child_hwnd, g_wv2.bounds_x, g_wv2.bounds_y,
                         g_wv2.bounds_w, g_wv2.bounds_h, TRUE);
        (void)ShowWindow(g_wv2.child_hwnd, g_wv2.visible ? SW_SHOWNA : SW_HIDE);
    }
    if (g_wv2.controller) {
        RECT r = { 0, 0, g_wv2.bounds_w, g_wv2.bounds_h };
        (void)ICoreWebView2Controller_put_Bounds(g_wv2.controller, r);
        (void)ICoreWebView2Controller_put_IsVisible(
            g_wv2.controller, g_wv2.visible ? TRUE : FALSE);
        (void)ICoreWebView2Controller_NotifyParentWindowPositionChanged(g_wv2.controller);
    }
}

void artery_wv2_flush_pending_url(void) {
    if (!g_wv2.has_pending_url || !g_wv2.webview) {
        return;
    }
    g_wv2.has_pending_url = 0u;
    WCHAR *wurl = artery_wv2_utf8_to_wide(g_wv2.pending_url, g_wv2.pending_url_len);
    g_wv2.pending_url_len = 0u;
    if (wurl) {
        g_wv2.last_hr = ICoreWebView2_Navigate(g_wv2.webview, wurl);
        artery_wv2_free_wide(wurl);
    }
}

int32_t artery_wv2_init(uint64_t parent_hwnd_u64,
                        const uint8_t *user_data_utf8,
                        uint64_t user_data_len) {
    HWND parent = (HWND)(uintptr_t)parent_hwnd_u64;
    if (!parent || !IsWindow(parent)) {
        artery_wv2_push_init_failed(E_INVALIDARG, "bad_parent");
        return -1;
    }
    if ((g_wv2.controller || g_wv2.init_pending) && g_wv2.parent_hwnd == parent) {
        return 0;
    }
    if (g_wv2.controller || g_wv2.init_pending || g_wv2.child_hwnd) {
        artery_wv2_shutdown();
    }
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (hr != S_OK && hr != S_FALSE && hr != RPC_E_CHANGED_MODE) {
        artery_wv2_push_init_failed(hr, "co_init");
        return -2;
    }
    hr = artery_wv2_ensure_loader();
    if (FAILED(hr)) {
        artery_wv2_push_init_failed(hr, "load_dll");
        return -3;
    }
    HINSTANCE hinst = GetModuleHandleW(NULL);
    if (!g_wv2.class_registered) {
        WNDCLASSEXW wc = {
            .cbSize = sizeof(WNDCLASSEXW),
            .lpfnWndProc = container_wndproc,
            .hInstance = hinst,
            .lpszClassName = ARTERY_WV2_CLASS_NAME
        };
        if (RegisterClassExW(&wc) || GetLastError() == ERROR_CLASS_ALREADY_EXISTS) {
            g_wv2.class_registered = TRUE;
        }
    }
    HWND child = CreateWindowExW(0, ARTERY_WV2_CLASS_NAME, L"",
                                 WS_CHILD | WS_CLIPSIBLINGS | WS_CLIPCHILDREN,
                                 g_wv2.bounds_x, g_wv2.bounds_y,
                                 g_wv2.bounds_w, g_wv2.bounds_h,
                                 parent, NULL, hinst, NULL);
    if (!child) {
        DWORD err = GetLastError();
        artery_wv2_push_init_failed(err != 0u ? HRESULT_FROM_WIN32(err) : E_FAIL, "create_hwnd");
        return -4;
    }
    g_wv2.parent_hwnd = parent;
    g_wv2.child_hwnd = child;
    g_wv2.shutting_down = 0u;
    g_wv2.generation++;
    g_wv2.init_pending = 1u;
    WCHAR *wuser = (user_data_utf8 && user_data_len > 0u)
                 ? artery_wv2_utf8_to_wide(user_data_utf8, user_data_len) : NULL;
    hr = artery_wv2_com_start_env(wuser, g_wv2.generation);
    artery_wv2_free_wide(wuser);
    if (FAILED(hr)) {
        g_wv2.init_pending = 0u;
        DestroyWindow(child);
        g_wv2.child_hwnd = NULL;
        g_wv2.parent_hwnd = NULL;
        artery_wv2_push_init_failed(hr, "create_env");
        return -5;
    }
    g_wv2.last_hr = S_OK;
    return 0;
}

int32_t artery_wv2_last_hr(void) {
    return (int32_t)g_wv2.last_hr;
}

int32_t artery_wv2_navigate(const uint8_t *url_utf8, uint64_t url_len) {
    if (!url_utf8 || url_len == 0u) {
        return -1;
    }
    if (!g_wv2.webview) {
        if (url_len >= ARTERY_WV2_PENDING_MAX) {
            return -2;
        }
        memcpy(g_wv2.pending_url, url_utf8, (size_t)url_len);
        g_wv2.pending_url[url_len] = 0u;
        g_wv2.pending_url_len = url_len;
        g_wv2.has_pending_url = 1u;
        return 0;
    }
    WCHAR *wurl = artery_wv2_utf8_to_wide(url_utf8, url_len);
    if (!wurl) {
        return -2;
    }
    HRESULT hr = ICoreWebView2_Navigate(g_wv2.webview, wurl);
    artery_wv2_free_wide(wurl);
    g_wv2.last_hr = hr;
    return SUCCEEDED(hr) ? 0 : -3;
}

void artery_wv2_go_back(void) {
    if (g_wv2.webview) {
        g_wv2.last_hr = ICoreWebView2_GoBack(g_wv2.webview);
    }
}

void artery_wv2_go_forward(void) {
    if (g_wv2.webview) {
        g_wv2.last_hr = ICoreWebView2_GoForward(g_wv2.webview);
    }
}

void artery_wv2_reload(void) {
    if (g_wv2.webview) {
        g_wv2.last_hr = ICoreWebView2_Reload(g_wv2.webview);
    }
}

void artery_wv2_set_bounds(int32_t x, int32_t y, int32_t w, int32_t h) {
    g_wv2.bounds_x = x;
    g_wv2.bounds_y = y;
    g_wv2.bounds_w = w < 0 ? 0 : w;
    g_wv2.bounds_h = h < 0 ? 0 : h;
    artery_wv2_apply_bounds_and_visibility();
}

void artery_wv2_set_visible(uint32_t visible) {
    g_wv2.visible = visible ? 1u : 0u;
    artery_wv2_apply_bounds_and_visibility();
}

void artery_wv2_shutdown(void) {
    g_wv2.shutting_down = 1u;
    g_wv2.generation++;
    g_wv2.init_pending = 0u;
    if (g_wv2.webview) {
        artery_wv2_com_remove_handlers(g_wv2.webview);
        (void)ICoreWebView2_Release(g_wv2.webview);
        g_wv2.webview = NULL;
    }
    if (g_wv2.controller) {
        (void)ICoreWebView2Controller_Close(g_wv2.controller);
        (void)ICoreWebView2Controller_Release(g_wv2.controller);
        g_wv2.controller = NULL;
    }
    if (g_wv2.env) {
        (void)ICoreWebView2Environment_Release(g_wv2.env);
        g_wv2.env = NULL;
    }
    if (g_wv2.child_hwnd) {
        DestroyWindow(g_wv2.child_hwnd);
        g_wv2.child_hwnd = NULL;
    }
    g_wv2.parent_hwnd = NULL;
    g_wv2.has_pending_url = 0u;
    g_wv2.pending_url_len = 0u;
    g_wv2.pending_url[0] = 0u;
    if (g_wv2.loader_mod) {
        FreeLibrary(g_wv2.loader_mod);
        g_wv2.loader_mod = NULL;
        g_wv2.create_env_fn = NULL;
    }
    artery_wv2_destroy_icons();
    g_wv2.last_hr = S_OK;
}
