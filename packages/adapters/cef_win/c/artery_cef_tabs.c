#include "artery_cef.h"
#include <string.h>

typedef struct TabVisSnap {
    HWND           hwnd;
    cef_browser_t *browser;
    int32_t        x, y, w, h;
    uint32_t       show;
    int32_t        mute_val; // -1 skip, 0 unmute, 1 mute
    int32_t        hide_val; // -1 from show, 0 visible, 1 hidden
} TabVisSnap;

static int32_t find_slot_by_id_locked(uint64_t tab_id) {
    for (uint32_t i = 0u; i < ARTERY_CEF_MAX_TABS; i++)
        if (g_cef.tabs[i].used && !g_cef.tabs[i].closing && g_cef.tabs[i].tab_id == tab_id) return (int32_t)i;
    return -1;
}

static void load_url_utf8(cef_browser_t *b, const uint8_t *url, uint64_t len) {
    if (!b || !url || len == 0u || !g_cef.fn.utf8_to_utf16 || !g_cef.fn.utf16_clear) return;
    cef_frame_t *frame = b->get_main_frame(b);
    if (!frame) return;
    cef_string_utf16_t u16 = { 0 };
    if (g_cef.fn.utf8_to_utf16((const char *)url, (size_t)len, &u16)) frame->load_url(frame, &u16);
    g_cef.fn.utf16_clear(&u16);
    frame->base.release(&frame->base);
}

static void snap_vis_locked(ArteryCefTab *t, uint32_t active, int32_t mute, int32_t hide, TabVisSnap *o) {
    memset(o, 0, sizeof(*o));
    o->hwnd = t->child_hwnd; o->x = g_cef.bounds_x; o->y = g_cef.bounds_y;
    o->w = g_cef.bounds_w; o->h = g_cef.bounds_h;
    o->show = (active && g_cef.visible && !t->suspended) ? 1u : 0u;
    o->mute_val = mute; o->hide_val = hide;
    if (t->browser) { t->browser->base.add_ref(&t->browser->base); o->browser = t->browser; }
}

static void apply_vis_snap(TabVisSnap *s) {
    artery_cef_host_sync();
    if (!artery_cef_osr_enabled() && s->hwnd && IsWindow(s->hwnd) && s->hwnd != g_cef.parent_hwnd) {
        if (s->show) {
            (void)SetWindowPos(s->hwnd, HWND_TOP, 0, 0, s->w, s->h,
                               SWP_NOACTIVATE | SWP_SHOWWINDOW);
        } else {
            (void)SetWindowPos(s->hwnd, NULL, 0, 0, s->w, s->h,
                               SWP_NOZORDER | SWP_NOACTIVATE | SWP_HIDEWINDOW);
        }
    }
    if (s->browser) {
        cef_browser_host_t *h = s->browser->get_host(s->browser);
        if (h) {
            if (s->mute_val == 0 || s->mute_val == 1) h->set_audio_muted(h, s->mute_val);
            h->was_hidden(h, (s->hide_val >= 0) ? s->hide_val : (s->show ? 0 : 1));
            if (s->show && h->is_window_rendering_disabled &&
                h->is_window_rendering_disabled(h) && h->invalidate) {
                h->invalidate(h, PET_VIEW);
            }
            h->base.release(&h->base);
        }
        s->browser->base.release(&s->browser->base);
    }
    if (s->show) artery_cef_schedule_pump(0);
}

static cef_browser_t *mark_closing_locked(uint32_t slot) {
    ArteryCefTab *t = &g_cef.tabs[slot];
    if (!t->used || t->closing) return NULL;
    t->closing = 1u;
    if (g_cef.has_active && g_cef.active_slot == slot) { g_cef.has_active = 0u; g_cef.active_slot = 0u; }
    if (t->browser) { t->browser->base.add_ref(&t->browser->base); return t->browser; }
    if (!t->creating) { t->closing = 0u; t->used = 0u; t->tab_id = 0u; }
    return NULL;
}

static void close_browser_ref(cef_browser_t *b) {
    if (!b) return;
    cef_browser_host_t *h = b->get_host(b);
    if (h) { h->close_browser(h, 1); h->base.release(&h->base); }
    b->base.release(&b->base);
}

static cef_browser_t *active_browser_ref(void) {
    AcquireSRWLockShared(&g_cef.tab_lock);
    cef_browser_t *b = NULL;
    if (g_cef.has_active && g_cef.active_slot < ARTERY_CEF_MAX_TABS) {
        ArteryCefTab *t = &g_cef.tabs[g_cef.active_slot];
        if (t->used && !t->closing && t->browser) { t->browser->base.add_ref(&t->browser->base); b = t->browser; }
    }
    ReleaseSRWLockShared(&g_cef.tab_lock);
    return b;
}

void artery_cef_on_browser_created(uint32_t slot, uint32_t gen, cef_browser_t *browser) {
    if (slot >= ARTERY_CEF_MAX_TABS || !browser) return;
    int bid = browser->get_identifier(browser);
    cef_browser_host_t *h = browser->get_host(browser);
    HWND child = (!artery_cef_osr_enabled() && h) ? h->get_window_handle(h) : NULL;
    if (h) h->base.release(&h->base);
    TabVisSnap snap = { 0 }; uint32_t reject = 0u, has_p = 0u;
    uint64_t plen = 0u; uint8_t pbuf[ARTERY_CEF_PENDING_MAX];
    cef_browser_t *rejected = NULL;
    AcquireSRWLockExclusive(&g_cef.tab_lock);
    ArteryCefTab *t = &g_cef.tabs[slot];
    if (!t->used || t->gen != gen) {
        browser->base.add_ref(&browser->base);
        rejected = browser; reject = 1u;
    } else if (InterlockedCompareExchange(&g_cef.shutting_down, 0, 0) || t->closing) {
        browser->base.add_ref(&browser->base);
        t->browser = browser; t->browser_id = bid; t->child_hwnd = child; t->creating = 0u; t->closing = 1u;
        g_cef.close_pending_mask |= (1u << slot); reject = 1u;
    } else {
        browser->base.add_ref(&browser->base);
        t->browser = browser; t->browser_id = bid; t->child_hwnd = child; t->creating = 0u;
        snap_vis_locked(t, (g_cef.has_active && g_cef.active_slot == slot) ? 1u : 0u, -1, -1, &snap);
        if (t->has_pending_url && t->pending_url_len > 0u) {
            has_p = 1u; plen = t->pending_url_len; memcpy(pbuf, t->pending_url, (size_t)plen);
            t->has_pending_url = 0u; t->pending_url_len = 0u;
        }
    }
    ReleaseSRWLockExclusive(&g_cef.tab_lock);
    if (reject) {
        if (child && IsWindow(child)) ShowWindow(child, SW_HIDE);
        if (rejected) close_browser_ref(rejected); else artery_cef_schedule_pump(0);
        return;
    }
    apply_vis_snap(&snap);
    if (has_p) load_url_utf8(browser, pbuf, plen);
}

void artery_cef_on_browser_closing(uint32_t slot, uint32_t gen, cef_browser_t *browser) {
    (void)browser;
    if (slot >= ARTERY_CEF_MAX_TABS) return;
    cef_browser_t *owned = NULL;
    AcquireSRWLockExclusive(&g_cef.tab_lock);
    ArteryCefTab *t = &g_cef.tabs[slot];
    if (t->gen == gen) {
        owned = t->browser; memset(t, 0, sizeof(*t)); t->gen = gen;
        g_cef.close_pending_mask &= ~(1u << slot);
        if (g_cef.has_active && g_cef.active_slot == slot) { g_cef.has_active = 0u; g_cef.active_slot = 0u; }
    }
    ReleaseSRWLockExclusive(&g_cef.tab_lock);
    if (owned) owned->base.release(&owned->base);
}

void artery_cef_drain_deferred_closes(void) {
    cef_browser_t *b[ARTERY_CEF_MAX_TABS];
    uint32_t count = 0u;
    AcquireSRWLockExclusive(&g_cef.tab_lock);
    uint32_t mask = g_cef.close_pending_mask;
    g_cef.close_pending_mask = 0u;
    for (uint32_t i = 0u; i < ARTERY_CEF_MAX_TABS; i++) {
        if ((mask & (1u << i)) && g_cef.tabs[i].browser) {
            g_cef.tabs[i].browser->base.add_ref(&g_cef.tabs[i].browser->base);
            b[count++] = g_cef.tabs[i].browser;
        }
    }
    ReleaseSRWLockExclusive(&g_cef.tab_lock);
    for (uint32_t i = 0u; i < count; i++) close_browser_ref(b[i]);
}

void artery_cef_exec_close_all_tabs(void) {
    cef_browser_t *b[ARTERY_CEF_MAX_TABS];
    AcquireSRWLockExclusive(&g_cef.tab_lock);
    for (uint32_t i = 0u; i < ARTERY_CEF_MAX_TABS; i++) b[i] = mark_closing_locked(i);
    ReleaseSRWLockExclusive(&g_cef.tab_lock);
    for (uint32_t i = 0u; i < ARTERY_CEF_MAX_TABS; i++) close_browser_ref(b[i]);
}

void artery_cef_exec_create_tab(uint64_t tab_id) {
    if (!InterlockedCompareExchange(&g_cef.initialized, 0, 0) || !g_cef.parent_hwnd ||
        InterlockedCompareExchange(&g_cef.shutting_down, 0, 0)) return;
    AcquireSRWLockExclusive(&g_cef.tab_lock);
    int32_t idx = -1;
    if (find_slot_by_id_locked(tab_id) < 0)
        for (uint32_t i = 0u; i < ARTERY_CEF_MAX_TABS; i++)
            if (!g_cef.tabs[i].used && !g_cef.tabs[i].closing) { idx = (int32_t)i; break; }
    if (idx < 0) { ReleaseSRWLockExclusive(&g_cef.tab_lock); return; }
    ArteryCefTab *t = &g_cef.tabs[(uint32_t)idx];
    uint32_t gen = t->gen + 1u;
    memset(t, 0, sizeof(*t));
    t->gen = gen; t->used = 1u; t->creating = 1u; t->tab_id = tab_id;
    if (!g_cef.has_active) { g_cef.has_active = 1u; g_cef.active_slot = (uint32_t)idx; }
    uint32_t show = (g_cef.has_active && g_cef.active_slot == (uint32_t)idx && g_cef.visible) ? 1u : 0u;
    uint32_t osr = artery_cef_osr_enabled();
    HWND wp = g_cef.host_hwnd ? g_cef.host_hwnd : g_cef.parent_hwnd;
    cef_window_info_t info = {
        .size = sizeof(info), .parent_window = osr ? g_cef.parent_hwnd : wp,
        .style = osr ? 0u : (WS_CHILD | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | (show ? WS_VISIBLE : 0u)),
        .bounds = { 0, 0, osr ? 0 : g_cef.bounds_w, osr ? 0 : g_cef.bounds_h },
        .windowless_rendering_enabled = (int)osr, .shared_texture_enabled = 0,
        .runtime_style = CEF_RUNTIME_STYLE_ALLOY,
    };
    ReleaseSRWLockExclusive(&g_cef.tab_lock);
    cef_browser_settings_t bs = { .size = sizeof(bs), .background_color = 0xFF0E0E10u, .windowless_frame_rate = osr ? 30 : 0 };
    cef_string_t blank = { 0 };
    if (!g_cef.fn.create_browser(&info, artery_cef_get_tab_client((uint32_t)idx, gen), &blank, &bs, NULL, NULL)) {
        AcquireSRWLockExclusive(&g_cef.tab_lock);
        t = &g_cef.tabs[(uint32_t)idx];
        if (t->gen == gen) { t->creating = 0u; t->used = 0u; t->tab_id = 0u; }
        if (g_cef.has_active && g_cef.active_slot == (uint32_t)idx) { g_cef.has_active = 0u; g_cef.active_slot = 0u; }
        ReleaseSRWLockExclusive(&g_cef.tab_lock);
        g_cef.last_error = -7;
    }
}

void artery_cef_exec_select_tab(uint64_t tab_id) {
    TabVisSnap snaps[ARTERY_CEF_MAX_TABS]; uint32_t n = 0u;
    AcquireSRWLockExclusive(&g_cef.tab_lock);
    int32_t idx = find_slot_by_id_locked(tab_id);
    if (idx >= 0) { g_cef.has_active = 1u; g_cef.active_slot = (uint32_t)idx; }
    else { g_cef.has_active = 0u; g_cef.active_slot = 0u; }
    for (uint32_t i = 0u; i < ARTERY_CEF_MAX_TABS; i++)
        if (g_cef.tabs[i].used && !g_cef.tabs[i].closing && (int32_t)i != idx)
            snap_vis_locked(&g_cef.tabs[i], 0u, -1, -1, &snaps[n++]);
    if (idx >= 0) {
        g_cef.tabs[(uint32_t)idx].suspended = 0u;
        snap_vis_locked(&g_cef.tabs[(uint32_t)idx], 1u, 0, 0, &snaps[n++]);
    }
    ReleaseSRWLockExclusive(&g_cef.tab_lock);
    for (uint32_t i = 0u; i < n; i++) apply_vis_snap(&snaps[i]);
}

static void set_tab_suspended(uint64_t tab_id, uint32_t susp) {
    TabVisSnap snap;
    AcquireSRWLockExclusive(&g_cef.tab_lock);
    int32_t idx = find_slot_by_id_locked(tab_id);
    if (idx < 0) { ReleaseSRWLockExclusive(&g_cef.tab_lock); return; }
    g_cef.tabs[(uint32_t)idx].suspended = susp;
    uint32_t active = (!susp && g_cef.has_active && g_cef.active_slot == (uint32_t)idx) ? 1u : 0u;
    snap_vis_locked(&g_cef.tabs[(uint32_t)idx], active, susp ? 1 : 0, susp ? 1 : 0, &snap);
    ReleaseSRWLockExclusive(&g_cef.tab_lock);
    apply_vis_snap(&snap);
}

void artery_cef_exec_suspend_tab(uint64_t id) { set_tab_suspended(id, 1u); }
void artery_cef_exec_resume_tab(uint64_t id) { set_tab_suspended(id, 0u); }
void artery_cef_exec_close_tab(uint64_t id) {
    AcquireSRWLockExclusive(&g_cef.tab_lock);
    int32_t idx = find_slot_by_id_locked(id);
    uint32_t was_active = (idx >= 0 && g_cef.has_active && g_cef.active_slot == (uint32_t)idx) ? 1u : 0u;
    HWND hide_hwnd = (idx >= 0) ? g_cef.tabs[(uint32_t)idx].child_hwnd : NULL;
    cef_browser_t *b = (idx >= 0) ? mark_closing_locked((uint32_t)idx) : NULL;
    ReleaseSRWLockExclusive(&g_cef.tab_lock);
    if (hide_hwnd && IsWindow(hide_hwnd)) (void)ShowWindow(hide_hwnd, SW_HIDE);
    close_browser_ref(b);
    if (b || was_active) artery_cef_schedule_pump(0);
}
void artery_cef_exec_discard_tab(uint64_t id) {
    if (InterlockedCompareExchange(&g_cef.shutting_down, 0, 0)) return;
    AcquireSRWLockExclusive(&g_cef.tab_lock);
    int32_t idx = find_slot_by_id_locked(id);
    cef_browser_t *b = (idx >= 0 && !(g_cef.has_active && g_cef.active_slot == (uint32_t)idx)) ? mark_closing_locked((uint32_t)idx) : NULL;
    ReleaseSRWLockExclusive(&g_cef.tab_lock);
    close_browser_ref(b);
}

void artery_cef_exec_navigate(const uint8_t *url, uint64_t len) {
    if (!url || len == 0u || len >= ARTERY_CEF_PENDING_MAX) return;
    cef_browser_t *b = NULL;
    for (int a = 0; a < 2; a++) {
        AcquireSRWLockExclusive(&g_cef.tab_lock);
        if (g_cef.has_active && g_cef.active_slot < ARTERY_CEF_MAX_TABS) {
            ArteryCefTab *t = &g_cef.tabs[g_cef.active_slot];
            if (t->used && !t->closing) {
                if (t->browser) { t->browser->base.add_ref(&t->browser->base); b = t->browser; }
                else { memcpy(t->pending_url, url, (size_t)len); t->pending_url[len] = 0u; t->pending_url_len = len; t->has_pending_url = 1u; }
                ReleaseSRWLockExclusive(&g_cef.tab_lock); break;
            }
        }
        ReleaseSRWLockExclusive(&g_cef.tab_lock);
        artery_cef_exec_create_tab(1u);
    }
    if (b) { load_url_utf8(b, url, len); b->base.release(&b->base); }
}

void artery_cef_exec_go_back(void) { cef_browser_t *b = active_browser_ref(); if (b) { if (b->can_go_back(b)) b->go_back(b); b->base.release(&b->base); } }
void artery_cef_exec_go_forward(void) { cef_browser_t *b = active_browser_ref(); if (b) { if (b->can_go_forward(b)) b->go_forward(b); b->base.release(&b->base); } }
void artery_cef_exec_reload(void) { cef_browser_t *b = active_browser_ref(); if (b) { b->reload(b); b->base.release(&b->base); } }
static void apply_active_vis(void) {
    TabVisSnap snap = { 0 }; uint32_t ok = 0u;
    AcquireSRWLockShared(&g_cef.tab_lock);
    if (g_cef.has_active && g_cef.active_slot < ARTERY_CEF_MAX_TABS && g_cef.tabs[g_cef.active_slot].used && !g_cef.tabs[g_cef.active_slot].closing)
        { snap_vis_locked(&g_cef.tabs[g_cef.active_slot], 1u, -1, -1, &snap); ok = 1u; }
    ReleaseSRWLockShared(&g_cef.tab_lock);
    if (ok) apply_vis_snap(&snap);
}
void artery_cef_exec_set_bounds(int32_t x, int32_t y, int32_t w, int32_t h) {
    AcquireSRWLockExclusive(&g_cef.tab_lock);
    g_cef.bounds_x = x; g_cef.bounds_y = y; g_cef.bounds_w = w < 0 ? 0 : w; g_cef.bounds_h = h < 0 ? 0 : h;
    ReleaseSRWLockExclusive(&g_cef.tab_lock);
    if (artery_cef_osr_enabled()) artery_cef_osr_sync_bounds();
    apply_active_vis();
}
void artery_cef_exec_set_visible(uint32_t v) {
    AcquireSRWLockExclusive(&g_cef.tab_lock); g_cef.visible = v ? 1u : 0u; ReleaseSRWLockExclusive(&g_cef.tab_lock);
    if (artery_cef_osr_enabled()) artery_cef_osr_sync_bounds();
    apply_active_vis();
}
