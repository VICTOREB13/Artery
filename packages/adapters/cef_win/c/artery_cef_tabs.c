#include "artery_cef.h"
#include <string.h>

static int32_t find_slot_by_id(uint64_t tab_id) {
    for (uint32_t i = 0u; i < ARTERY_CEF_MAX_TABS; i++) {
        if (g_cef.tabs[i].used && !g_cef.tabs[i].closing && g_cef.tabs[i].tab_id == tab_id) {
            return (int32_t)i;
        }
    }
    return -1;
}

static int32_t find_free_slot(void) {
    for (uint32_t i = 0u; i < ARTERY_CEF_MAX_TABS; i++) {
        if (!g_cef.tabs[i].used && !g_cef.tabs[i].closing) return (int32_t)i;
    }
    return -1;
}

static void load_url_utf8(cef_browser_t *browser, const uint8_t *url_utf8, uint64_t url_len) {
    if (!browser || !url_utf8 || url_len == 0u || !g_cef.fn.utf8_to_utf16 || !g_cef.fn.utf16_clear) {
        return;
    }
    cef_frame_t *frame = browser->get_main_frame(browser);
    if (!frame) return;
    cef_string_utf16_t u16 = { 0 };
    if (g_cef.fn.utf8_to_utf16((const char *)url_utf8, (size_t)url_len, &u16)) {
        frame->load_url(frame, &u16);
    }
    g_cef.fn.utf16_clear(&u16);
    frame->base.release(&frame->base);
}

uint32_t artery_cef_is_active_browser(cef_browser_t *browser) {
    if (!browser || !g_cef.has_active || g_cef.active_slot >= ARTERY_CEF_MAX_TABS) return 0u;
    ArteryCefTab *t = &g_cef.tabs[g_cef.active_slot];
    if (!t->used || t->closing || !t->browser) return 0u;
    return (t->browser_id == browser->get_identifier(browser)) ? 1u : 0u;
}

void artery_cef_apply_tab_bounds_visibility(ArteryCefTab *tab, uint32_t is_active) {
    if (!tab) return;
    uint32_t show = (is_active != 0u && g_cef.visible != 0u && tab->suspended == 0u) ? 1u : 0u;
    if (tab->child_hwnd) {
        (void)MoveWindow(tab->child_hwnd, g_cef.bounds_x, g_cef.bounds_y,
                         g_cef.bounds_w, g_cef.bounds_h, show ? TRUE : FALSE);
        (void)ShowWindow(tab->child_hwnd, show ? SW_SHOWNA : SW_HIDE);
    }
    if (tab->browser) {
        cef_browser_host_t *host = tab->browser->get_host(tab->browser);
        if (host) {
            host->was_hidden(host, show ? 0 : 1);
            host->base.release(&host->base);
        }
    }
}

void artery_cef_on_browser_created(uint32_t slot, uint32_t gen, cef_browser_t *browser) {
    if (slot >= ARTERY_CEF_MAX_TABS || !browser) return;
    ArteryCefTab *tab = &g_cef.tabs[slot];
    if (!tab->used || tab->gen != gen || g_cef.shutting_down != 0u || tab->closing != 0u) {
        cef_browser_host_t *host = browser->get_host(browser);
        if (host) { host->close_browser(host, 1); host->base.release(&host->base); }
        return;
    }
    browser->base.add_ref(&browser->base);
    tab->browser = browser;
    tab->browser_id = browser->get_identifier(browser);
    tab->creating = 0u;
    cef_browser_host_t *host = browser->get_host(browser);
    if (host) {
        tab->child_hwnd = host->get_window_handle(host);
        host->base.release(&host->base);
    }
    uint32_t is_active = (g_cef.has_active && g_cef.active_slot == slot) ? 1u : 0u;
    artery_cef_apply_tab_bounds_visibility(tab, is_active);
    if (tab->has_pending_url) {
        tab->has_pending_url = 0u;
        load_url_utf8(browser, tab->pending_url, tab->pending_url_len);
        tab->pending_url_len = 0u;
    }
}

void artery_cef_on_browser_closing(uint32_t slot, uint32_t gen, cef_browser_t *browser) {
    (void)browser;
    if (slot >= ARTERY_CEF_MAX_TABS) return;
    ArteryCefTab *tab = &g_cef.tabs[slot];
    if (tab->gen != gen) return;
    cef_browser_t *owned = tab->browser;
    uint32_t next_gen = tab->gen;
    memset(tab, 0, sizeof(*tab));
    tab->gen = next_gen;
    if (g_cef.has_active && g_cef.active_slot == slot) {
        g_cef.has_active = 0u; g_cef.active_slot = 0u;
    }
    if (owned) owned->base.release(&owned->base);
}

static void close_slot(uint32_t slot_idx) {
    ArteryCefTab *tab = &g_cef.tabs[slot_idx];
    if (!tab->used || tab->closing) return;
    tab->closing = 1u;
    if (g_cef.has_active && g_cef.active_slot == slot_idx) {
        g_cef.has_active = 0u; g_cef.active_slot = 0u;
    }
    if (tab->browser) {
        cef_browser_host_t *host = tab->browser->get_host(tab->browser);
        if (host) { host->close_browser(host, 1); host->base.release(&host->base); }
    } else if (!tab->creating) {
        tab->closing = 0u; tab->used = 0u; tab->tab_id = 0u;
    }
}

void artery_cef_close_all_tabs(void) {
    for (uint32_t i = 0u; i < ARTERY_CEF_MAX_TABS; i++) close_slot(i);
}

uint32_t artery_cef_any_tab_alive(void) {
    for (uint32_t i = 0u; i < ARTERY_CEF_MAX_TABS; i++) {
        if (g_cef.tabs[i].browser || g_cef.tabs[i].creating) return 1u;
    }
    return 0u;
}

void artery_cef_create_tab(uint64_t tab_id) {
    if (!g_cef.initialized || !g_cef.parent_hwnd || g_cef.shutting_down != 0u) return;
    if (find_slot_by_id(tab_id) >= 0) return;
    int32_t idx = find_free_slot();
    if (idx < 0) return;
    ArteryCefTab *tab = &g_cef.tabs[(uint32_t)idx];
    uint32_t next_gen = tab->gen + 1u;
    memset(tab, 0, sizeof(*tab));
    tab->gen = next_gen; tab->used = 1u; tab->creating = 1u; tab->tab_id = tab_id;
    if (!g_cef.has_active) { g_cef.has_active = 1u; g_cef.active_slot = (uint32_t)idx; }

    uint32_t show = (g_cef.has_active && g_cef.active_slot == (uint32_t)idx && g_cef.visible) ? 1u : 0u;
    cef_window_info_t info = {
        .size = sizeof(cef_window_info_t),
        .style = WS_CHILD | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | (show ? WS_VISIBLE : 0u),
        .parent_window = g_cef.parent_hwnd,
        .bounds = { g_cef.bounds_x, g_cef.bounds_y, g_cef.bounds_w, g_cef.bounds_h },
        .runtime_style = CEF_RUNTIME_STYLE_ALLOY,
    };
    cef_browser_settings_t bset = { .size = sizeof(cef_browser_settings_t), .background_color = 0xFF0E0E10u };
    cef_string_t blank = { 0 };
    cef_client_t *cli = artery_cef_get_tab_client((uint32_t)idx, tab->gen);
    if (!g_cef.fn.create_browser(&info, cli, &blank, &bset, NULL, NULL)) {
        tab->creating = 0u; tab->used = 0u; tab->tab_id = 0u;
        if (g_cef.has_active && g_cef.active_slot == (uint32_t)idx) {
            g_cef.has_active = 0u; g_cef.active_slot = 0u;
        }
        g_cef.last_error = -7;
    }
}

static ArteryCefTab *active_tab(uint32_t auto_create) {
    if (g_cef.has_active && g_cef.active_slot < ARTERY_CEF_MAX_TABS) {
        ArteryCefTab *cur = &g_cef.tabs[g_cef.active_slot];
        if (cur->used && !cur->closing) return cur;
    }
    if (!auto_create || !g_cef.initialized || g_cef.shutting_down != 0u) return NULL;
    artery_cef_create_tab(1u);
    if (g_cef.has_active && g_cef.active_slot < ARTERY_CEF_MAX_TABS) {
        ArteryCefTab *cur = &g_cef.tabs[g_cef.active_slot];
        if (cur->used && !cur->closing) return cur;
    }
    return NULL;
}

void artery_cef_select_tab(uint64_t tab_id) {
    if (!g_cef.initialized || g_cef.shutting_down != 0u) return;
    int32_t idx = find_slot_by_id(tab_id);
    if (idx < 0) return;
    uint32_t target = (uint32_t)idx;
    g_cef.has_active = 1u;
    g_cef.active_slot = target;
    for (uint32_t i = 0u; i < ARTERY_CEF_MAX_TABS; i++) {
        if (g_cef.tabs[i].used && !g_cef.tabs[i].closing && i != target) {
            artery_cef_apply_tab_bounds_visibility(&g_cef.tabs[i], 0u);
        }
    }
    g_cef.tabs[target].suspended = 0u;
    artery_cef_apply_tab_bounds_visibility(&g_cef.tabs[target], 1u);
}

void artery_cef_close_tab(uint64_t tab_id) {
    int32_t idx = find_slot_by_id(tab_id);
    if (idx >= 0) close_slot((uint32_t)idx);
}

void artery_cef_suspend_tab(uint64_t tab_id) {
    int32_t idx = find_slot_by_id(tab_id);
    if (idx < 0) return;
    ArteryCefTab *tab = &g_cef.tabs[(uint32_t)idx];
    tab->suspended = 1u;
    artery_cef_apply_tab_bounds_visibility(tab, 0u);
}

void artery_cef_resume_tab(uint64_t tab_id) {
    int32_t idx = find_slot_by_id(tab_id);
    if (idx < 0) return;
    ArteryCefTab *tab = &g_cef.tabs[(uint32_t)idx];
    tab->suspended = 0u;
    uint32_t is_active = (g_cef.has_active && g_cef.active_slot == (uint32_t)idx) ? 1u : 0u;
    artery_cef_apply_tab_bounds_visibility(tab, is_active);
}

void artery_cef_discard_tab(uint64_t tab_id) {
    if (g_cef.shutting_down != 0u) return;
    int32_t idx = find_slot_by_id(tab_id);
    if (idx < 0) return;
    if (g_cef.has_active && g_cef.active_slot == (uint32_t)idx) return;
    close_slot((uint32_t)idx);
}

int32_t artery_cef_navigate(const uint8_t *url_utf8, uint64_t url_len) {
    if (!url_utf8 || url_len == 0u) return -1;
    ArteryCefTab *tab = active_tab(1u);
    if (!tab) { g_cef.last_error = -3; return -3; }
    if (!tab->browser) {
        if (url_len >= ARTERY_CEF_PENDING_MAX) return -2;
        memcpy(tab->pending_url, url_utf8, (size_t)url_len);
        tab->pending_url[url_len] = 0u;
        tab->pending_url_len = url_len;
        tab->has_pending_url = 1u;
        return 0;
    }
    load_url_utf8(tab->browser, url_utf8, url_len);
    return 0;
}

void artery_cef_go_back(void) {
    ArteryCefTab *t = active_tab(0u);
    if (t && t->browser && t->browser->can_go_back(t->browser)) t->browser->go_back(t->browser);
}
void artery_cef_go_forward(void) {
    ArteryCefTab *t = active_tab(0u);
    if (t && t->browser && t->browser->can_go_forward(t->browser)) t->browser->go_forward(t->browser);
}
void artery_cef_reload(void) {
    ArteryCefTab *t = active_tab(0u);
    if (t && t->browser) t->browser->reload(t->browser);
}
void artery_cef_set_bounds(int32_t x, int32_t y, int32_t w, int32_t h) {
    g_cef.bounds_x = x; g_cef.bounds_y = y;
    g_cef.bounds_w = w < 0 ? 0 : w; g_cef.bounds_h = h < 0 ? 0 : h;
    ArteryCefTab *t = active_tab(0u);
    if (t) artery_cef_apply_tab_bounds_visibility(t, 1u);
}
void artery_cef_set_visible(uint32_t visible) {
    g_cef.visible = visible ? 1u : 0u;
    ArteryCefTab *t = active_tab(0u);
    if (t) artery_cef_apply_tab_bounds_visibility(t, 1u);
}
