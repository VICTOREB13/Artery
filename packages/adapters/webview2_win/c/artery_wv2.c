#include "artery_wv2.h"
#include <string.h>

ArteryWv2State g_wv2 = {
    .eco_profile = 1u,
    .tracker_blocking = 1u,
    .evt_lock = SRWLOCK_INIT
};

int32_t artery_wv2_init(uint64_t parent_hwnd_u64,
                        const uint8_t *user_data_utf8,
                        uint64_t user_data_len) {
    HWND parent = (HWND)(uintptr_t)parent_hwnd_u64;
    if (!parent || !IsWindow(parent)) {
        artery_wv2_push_init_failed(E_INVALIDARG, "bad_parent");
        return -1;
    }
    if ((g_wv2.env || g_wv2.env_pending) && g_wv2.parent_hwnd == parent) {
        return 0;
    }
    if (g_wv2.env || g_wv2.env_pending || g_wv2.parent_hwnd) {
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
    if (!artery_wv2_ensure_class()) {
        DWORD err = GetLastError();
        artery_wv2_push_init_failed(err != 0u ? HRESULT_FROM_WIN32(err) : E_FAIL, "reg_class");
        return -4;
    }
    g_wv2.parent_hwnd = parent;
    (void)artery_wv2_host_init(parent);
    g_wv2.shutting_down = 0u;
    g_wv2.generation++;
    g_wv2.env_pending = 1u;
    WCHAR *wuser = (user_data_utf8 && user_data_len > 0u)
                 ? artery_wv2_utf8_to_wide(user_data_utf8, user_data_len) : NULL;
    hr = artery_wv2_com_start_env(wuser, g_wv2.generation);
    artery_wv2_free_wide(wuser);
    if (FAILED(hr)) {
        artery_wv2_host_destroy();
        g_wv2.env_pending = 0u;
        artery_wv2_host_destroy();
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
    ArteryWv2Tab *tab = artery_wv2_active_tab(1u);
    if (!tab) {
        g_wv2.last_hr = HRESULT_FROM_WIN32(ERROR_NOT_READY);
        return -3;
    }
    if (!tab->webview) {
        if (url_len >= ARTERY_WV2_PENDING_MAX) {
            return -2;
        }
        memcpy(tab->pending_url, url_utf8, (size_t)url_len);
        tab->pending_url[url_len] = 0u;
        tab->pending_url_len = url_len;
        tab->has_pending_url = 1u;
        return 0;
    }
    WCHAR *wurl = artery_wv2_utf8_to_wide(url_utf8, url_len);
    if (!wurl) {
        return -2;
    }
    HRESULT hr = ICoreWebView2_Navigate(tab->webview, wurl);
    artery_wv2_free_wide(wurl);
    g_wv2.last_hr = hr;
    return SUCCEEDED(hr) ? 0 : -3;
}

void artery_wv2_go_back(void) {
    ArteryWv2Tab *tab = artery_wv2_active_tab(1u);
    if (tab && tab->webview) {
        g_wv2.last_hr = ICoreWebView2_GoBack(tab->webview);
    }
}

void artery_wv2_go_forward(void) {
    ArteryWv2Tab *tab = artery_wv2_active_tab(1u);
    if (tab && tab->webview) {
        g_wv2.last_hr = ICoreWebView2_GoForward(tab->webview);
    }
}

void artery_wv2_reload(void) {
    ArteryWv2Tab *tab = artery_wv2_active_tab(1u);
    if (tab && tab->webview) {
        g_wv2.last_hr = ICoreWebView2_Reload(tab->webview);
    }
}

void artery_wv2_set_bounds(int32_t x, int32_t y, int32_t w, int32_t h) {
    g_wv2.bounds_x = x;
    g_wv2.bounds_y = y;
    g_wv2.bounds_w = w < 0 ? 0 : w;
    g_wv2.bounds_h = h < 0 ? 0 : h;
    ArteryWv2Tab *tab = artery_wv2_active_tab(1u);
    if (tab) {
        artery_wv2_apply_tab_bounds_visibility(tab, 1u);
    }
}

void artery_wv2_set_visible(uint32_t visible) {
    g_wv2.visible = visible ? 1u : 0u;
    ArteryWv2Tab *tab = artery_wv2_active_tab(1u);
    if (tab) {
        artery_wv2_apply_tab_bounds_visibility(tab, 1u);
    }
}

void artery_wv2_shutdown(void) {
    g_wv2.shutting_down = 1u;
    g_wv2.generation++;
    g_wv2.env_pending = 0u;
    artery_wv2_close_all_tabs();
    if (g_wv2.env) {
        (void)ICoreWebView2Environment_Release(g_wv2.env);
        g_wv2.env = NULL;
    }
    artery_wv2_host_destroy();
    g_wv2.parent_hwnd = NULL;
    g_wv2.has_active = 0u;
    g_wv2.active_slot = 0u;
    if (g_wv2.loader_mod) {
        FreeLibrary(g_wv2.loader_mod);
        g_wv2.loader_mod = NULL;
        g_wv2.create_env_fn = NULL;
    }
    artery_wv2_destroy_icons();
    g_wv2.last_hr = S_OK;
}
