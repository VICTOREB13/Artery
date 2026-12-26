#include "artery_wv2.h"

static ArteryWv2Tab *find_tab_by_hwnd(HWND hwnd) {
    for (uint32_t i = 0u; i < ARTERY_WV2_MAX_TABS; i++) {
        if (g_wv2.tabs[i].used && g_wv2.tabs[i].child_hwnd == hwnd) {
            return &g_wv2.tabs[i];
        }
    }
    return NULL;
}

static LRESULT CALLBACK container_wndproc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    switch (msg) {
    case WM_SIZE: {
        ArteryWv2Tab *tab = find_tab_by_hwnd(hwnd);
        if (tab && tab->controller) {
            RECT r = { 0, 0, (LONG)LOWORD(lparam), (LONG)HIWORD(lparam) };
            (void)ICoreWebView2Controller_put_Bounds(tab->controller, r);
        }
        return 0;
    }
    case WM_WINDOWPOSCHANGED: {
        ArteryWv2Tab *tab = find_tab_by_hwnd(hwnd);
        if (tab && tab->controller) {
            (void)ICoreWebView2Controller_NotifyParentWindowPositionChanged(tab->controller);
        }
        break;
    }
    case WM_ERASEBKGND:
        return 1;
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

BOOL artery_wv2_ensure_class(void) {
    if (g_wv2.class_registered) {
        return TRUE;
    }
    HINSTANCE hinst = GetModuleHandleW(NULL);
    WNDCLASSEXW wc = {
        .cbSize = sizeof(WNDCLASSEXW),
        .lpfnWndProc = container_wndproc,
        .hInstance = hinst,
        .lpszClassName = ARTERY_WV2_CLASS_NAME
    };
    if (RegisterClassExW(&wc) || GetLastError() == ERROR_CLASS_ALREADY_EXISTS) {
        g_wv2.class_registered = TRUE;
        return TRUE;
    }
    return FALSE;
}

static int32_t find_slot_by_id(uint64_t tab_id) {
    for (uint32_t i = 0u; i < ARTERY_WV2_MAX_TABS; i++) {
        if (g_wv2.tabs[i].used && g_wv2.tabs[i].tab_id == tab_id) {
            return (int32_t)i;
        }
    }
    return -1;
}

static int32_t find_free_slot(void) {
    for (uint32_t i = 0u; i < ARTERY_WV2_MAX_TABS; i++) {
        if (!g_wv2.tabs[i].used) {
            return (int32_t)i;
        }
    }
    return -1;
}

void artery_wv2_apply_tab_bounds_visibility(ArteryWv2Tab *tab, uint32_t is_active) {
    if (!tab) {
        return;
    }
    artery_wv2_host_sync();
    uint32_t show = (is_active != 0u && g_wv2.visible != 0u) ? 1u : 0u;
    if (tab->child_hwnd) {
        (void)MoveWindow(tab->child_hwnd, 0, 0,
                         g_wv2.bounds_w, g_wv2.bounds_h, show ? TRUE : FALSE);
        (void)ShowWindow(tab->child_hwnd, show ? SW_SHOWNA : SW_HIDE);
    }
    if (tab->controller) {
        RECT r = { 0, 0, g_wv2.bounds_w, g_wv2.bounds_h };
        (void)ICoreWebView2Controller_put_Bounds(tab->controller, r);
        (void)ICoreWebView2Controller_put_IsVisible(tab->controller, show ? TRUE : FALSE);
        (void)ICoreWebView2Controller_NotifyParentWindowPositionChanged(tab->controller);
    }
    if (show && tab->child_hwnd) {
        (void)RedrawWindow(tab->child_hwnd, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN);
        (void)UpdateWindow(tab->child_hwnd);
    }
}

void artery_wv2_flush_tab_pending_url(ArteryWv2Tab *tab) {
    if (!tab || !tab->has_pending_url || !tab->webview) {
        return;
    }
    tab->has_pending_url = 0u;
    WCHAR *wurl = artery_wv2_utf8_to_wide(tab->pending_url, tab->pending_url_len);
    tab->pending_url_len = 0u;
    if (wurl) {
        g_wv2.last_hr = ICoreWebView2_Navigate(tab->webview, wurl);
        artery_wv2_free_wide(wurl);
    }
}

void artery_wv2_close_slot(uint32_t slot_idx) {
    ArteryWv2Tab *tab = &g_wv2.tabs[slot_idx];
    if (!tab->used) {
        return;
    }
    tab->gen++;
    tab->ctrl_pending = 0u;
    artery_wv2_com_remove_tab_handlers(tab);
    if (tab->webview) {
        (void)ICoreWebView2_Release(tab->webview);
        tab->webview = NULL;
    }
    if (tab->controller) {
        (void)ICoreWebView2Controller_Close(tab->controller);
        (void)ICoreWebView2Controller_Release(tab->controller);
        tab->controller = NULL;
    }
    if (tab->child_hwnd) {
        DestroyWindow(tab->child_hwnd);
        tab->child_hwnd = NULL;
    }
    tab->has_pending_url = 0u;
    tab->pending_url_len = 0u;
    tab->pending_url[0] = 0u;
    tab->tab_id = 0u;
    tab->used = 0u;
    if (g_wv2.has_active && g_wv2.active_slot == slot_idx) {
        g_wv2.has_active = 0u;
        g_wv2.active_slot = 0u;
    }
}

void artery_wv2_close_all_tabs(void) {
    for (uint32_t i = 0u; i < ARTERY_WV2_MAX_TABS; i++) {
        artery_wv2_close_slot(i);
    }
}

void artery_wv2_create_tab(uint64_t tab_id) {
    if (!g_wv2.parent_hwnd || g_wv2.shutting_down != 0u || !IsWindow(g_wv2.parent_hwnd)) {
        return;
    }
    if (find_slot_by_id(tab_id) >= 0) {
        return;
    }
    int32_t idx = find_free_slot();
    if (idx < 0 || !artery_wv2_ensure_class()) {
        return;
    }
    HINSTANCE hinst = GetModuleHandleW(NULL);
    HWND win_parent = g_wv2.host_hwnd ? g_wv2.host_hwnd : g_wv2.parent_hwnd;
    HWND child = CreateWindowExW(0, ARTERY_WV2_CLASS_NAME, L"",
                                 WS_CHILD | WS_CLIPSIBLINGS | WS_CLIPCHILDREN,
                                 0, 0,
                                 g_wv2.bounds_w, g_wv2.bounds_h,
                                 win_parent, NULL, hinst, NULL);
    if (!child) {
        DWORD err = GetLastError();
        artery_wv2_push_init_failed(err != 0u ? HRESULT_FROM_WIN32(err) : E_FAIL, "create_hwnd");
        return;
    }
    ArteryWv2Tab *tab = &g_wv2.tabs[(uint32_t)idx];
    tab->gen++;
    tab->used = 1u;
    tab->tab_id = tab_id;
    tab->ctrl_pending = 0u;
    tab->child_hwnd = child;
    tab->controller = NULL;
    tab->webview = NULL;
    tab->has_pending_url = 0u;
    tab->pending_url_len = 0u;
    if (!g_wv2.has_active) {
        g_wv2.has_active = 1u;
        g_wv2.active_slot = (uint32_t)idx;
    }
    if (g_wv2.env) {
        HRESULT hr = artery_wv2_com_create_controller((uint32_t)idx);
        if (FAILED(hr)) {
            artery_wv2_push_init_failed(hr, "create_ctrl");
        }
    }
}

void artery_wv2_select_tab(uint64_t tab_id) {
    if (!g_wv2.parent_hwnd || g_wv2.shutting_down != 0u) {
        return;
    }
    int32_t idx = find_slot_by_id(tab_id);
    if (idx < 0) {
        for (uint32_t i = 0u; i < ARTERY_WV2_MAX_TABS; i++) {
            if (g_wv2.tabs[i].used) {
                artery_wv2_apply_tab_bounds_visibility(&g_wv2.tabs[i], 0u);
            }
        }
        g_wv2.has_active = 0u;
        g_wv2.active_slot = 0u;
        return;
    }
    uint32_t target = (uint32_t)idx;
    g_wv2.has_active = 1u;
    g_wv2.active_slot = target;
    for (uint32_t i = 0u; i < ARTERY_WV2_MAX_TABS; i++) {
        if (g_wv2.tabs[i].used && i != target) {
            artery_wv2_apply_tab_bounds_visibility(&g_wv2.tabs[i], 0u);
        }
    }
    artery_wv2_resume_tab(tab_id);
    artery_wv2_apply_tab_bounds_visibility(&g_wv2.tabs[target], 1u);
}

void artery_wv2_close_tab(uint64_t tab_id) {
    int32_t idx = find_slot_by_id(tab_id);
    if (idx >= 0) {
        artery_wv2_close_slot((uint32_t)idx);
    }
}

ArteryWv2Tab *artery_wv2_active_tab(uint32_t auto_create) {
    if (g_wv2.has_active && g_wv2.active_slot < ARTERY_WV2_MAX_TABS) {
        ArteryWv2Tab *cur = &g_wv2.tabs[g_wv2.active_slot];
        if (cur->used) {
            return cur;
        }
    }
    if (!auto_create || !g_wv2.parent_hwnd || g_wv2.shutting_down != 0u) {
        return NULL;
    }
    artery_wv2_create_tab(1u);
    if (g_wv2.has_active && g_wv2.active_slot < ARTERY_WV2_MAX_TABS) {
        ArteryWv2Tab *cur = &g_wv2.tabs[g_wv2.active_slot];
        if (cur->used) {
            return cur;
        }
    }
    return NULL;
}
