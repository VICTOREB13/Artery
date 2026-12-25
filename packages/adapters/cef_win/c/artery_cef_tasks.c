#include "artery_cef.h"
#include <string.h>

typedef struct ArteryCefTask {
    cef_task_t    task;
    volatile LONG ref_count;
    uint32_t      kind;
    uint64_t      tab_id;
    int32_t       x;
    int32_t       y;
    int32_t       w;
    int32_t       h;
    uint32_t      flag;
    uint64_t      url_len;
    uint8_t      *url_buf;
} ArteryCefTask;

static void CEF_CALLBACK task_add_ref(cef_base_ref_counted_t *self) {
    (void)InterlockedIncrement(&((ArteryCefTask *)self)->ref_count);
}

static int CEF_CALLBACK task_release(cef_base_ref_counted_t *self) {
    ArteryCefTask *t = (ArteryCefTask *)self;
    if (InterlockedDecrement(&t->ref_count) == 0) {
        if (t->url_buf) HeapFree(GetProcessHeap(), 0, t->url_buf);
        HeapFree(GetProcessHeap(), 0, t);
        return 1;
    }
    return 0;
}

static int CEF_CALLBACK task_has_one_ref(cef_base_ref_counted_t *self) {
    return (InterlockedCompareExchange(&((ArteryCefTask *)self)->ref_count, 0, 0) == 1) ? 1 : 0;
}

static int CEF_CALLBACK task_has_at_least_one_ref(cef_base_ref_counted_t *self) {
    return (InterlockedCompareExchange(&((ArteryCefTask *)self)->ref_count, 0, 0) >= 1) ? 1 : 0;
}

static void run_task_payload(uint32_t kind, uint64_t tab_id,
                             int32_t x, int32_t y, int32_t w, int32_t h,
                             uint32_t flag,
                             const uint8_t *url, uint64_t url_len) {
    switch (kind) {
        case ARTERY_TASK_CREATE_TAB:     artery_cef_exec_create_tab(tab_id); break;
        case ARTERY_TASK_SELECT_TAB:     artery_cef_exec_select_tab(tab_id); break;
        case ARTERY_TASK_CLOSE_TAB:      artery_cef_exec_close_tab(tab_id); break;
        case ARTERY_TASK_SUSPEND_TAB:    artery_cef_exec_suspend_tab(tab_id); break;
        case ARTERY_TASK_RESUME_TAB:     artery_cef_exec_resume_tab(tab_id); break;
        case ARTERY_TASK_DISCARD_TAB:    artery_cef_exec_discard_tab(tab_id); break;
        case ARTERY_TASK_NAVIGATE:       artery_cef_exec_navigate(url, url_len); break;
        case ARTERY_TASK_GO_BACK:        artery_cef_exec_go_back(); break;
        case ARTERY_TASK_GO_FORWARD:     artery_cef_exec_go_forward(); break;
        case ARTERY_TASK_RELOAD:         artery_cef_exec_reload(); break;
        case ARTERY_TASK_SET_BOUNDS:     artery_cef_exec_set_bounds(x, y, w, h); break;
        case ARTERY_TASK_SET_VISIBLE:    artery_cef_exec_set_visible(flag); break;
        case ARTERY_TASK_CLOSE_ALL_TABS: artery_cef_exec_close_all_tabs(); break;
        default: break;
    }
}

static void CEF_CALLBACK task_execute(cef_task_t *self) {
    ArteryCefTask *t = (ArteryCefTask *)self;
    run_task_payload(t->kind, t->tab_id, t->x, t->y, t->w, t->h,
                     t->flag, t->url_buf, t->url_len);
}

uint32_t artery_cef_dispatch_ui(uint32_t kind, uint64_t tab_id,
                                int32_t x, int32_t y, int32_t w, int32_t h,
                                uint32_t flag,
                                const uint8_t *url, uint64_t url_len) {
    if (!InterlockedCompareExchange(&g_cef.initialized, 0, 0)) return 0u;
    if (!g_cef.mt_loop || (g_cef.fn.currently_on && g_cef.fn.currently_on(TID_UI))) {
        run_task_payload(kind, tab_id, x, y, w, h, flag, url, url_len);
        return 1u;
    }
    if (!g_cef.fn.post_task) return 0u;
    ArteryCefTask *t = (ArteryCefTask *)HeapAlloc(
        GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(ArteryCefTask));
    if (!t) return 0u;
    if (url && url_len > 0u) {
        t->url_buf = (uint8_t *)HeapAlloc(GetProcessHeap(), 0, (size_t)url_len + 1u);
        if (!t->url_buf) { HeapFree(GetProcessHeap(), 0, t); return 0u; }
        memcpy(t->url_buf, url, (size_t)url_len);
        t->url_buf[url_len] = 0u;
        t->url_len = url_len;
    }
    t->task.base.size = sizeof(cef_task_t);
    t->task.base.add_ref = task_add_ref;
    t->task.base.release = task_release;
    t->task.base.has_one_ref = task_has_one_ref;
    t->task.base.has_at_least_one_ref = task_has_at_least_one_ref;
    t->task.execute = task_execute;
    t->ref_count = 1;
    t->kind = kind; t->tab_id = tab_id;
    t->x = x; t->y = y; t->w = w; t->h = h; t->flag = flag;
    // CEF adopts the initial reference passed to cef_post_task (releases after execute or on failure).
    return g_cef.fn.post_task(TID_UI, &t->task) ? 1u : 0u;
}

void artery_cef_close_all_tabs(void) {
    (void)artery_cef_dispatch_ui(ARTERY_TASK_CLOSE_ALL_TABS, 0u, 0, 0, 0, 0, 0u, NULL, 0u);
}
void artery_cef_create_tab(uint64_t id) {
    (void)artery_cef_dispatch_ui(ARTERY_TASK_CREATE_TAB, id, 0, 0, 0, 0, 0u, NULL, 0u);
}
void artery_cef_select_tab(uint64_t id) {
    (void)artery_cef_dispatch_ui(ARTERY_TASK_SELECT_TAB, id, 0, 0, 0, 0, 0u, NULL, 0u);
}
void artery_cef_close_tab(uint64_t id) {
    (void)artery_cef_dispatch_ui(ARTERY_TASK_CLOSE_TAB, id, 0, 0, 0, 0, 0u, NULL, 0u);
}
void artery_cef_suspend_tab(uint64_t id) {
    (void)artery_cef_dispatch_ui(ARTERY_TASK_SUSPEND_TAB, id, 0, 0, 0, 0, 0u, NULL, 0u);
}
void artery_cef_resume_tab(uint64_t id) {
    (void)artery_cef_dispatch_ui(ARTERY_TASK_RESUME_TAB, id, 0, 0, 0, 0, 0u, NULL, 0u);
}
void artery_cef_discard_tab(uint64_t id) {
    (void)artery_cef_dispatch_ui(ARTERY_TASK_DISCARD_TAB, id, 0, 0, 0, 0, 0u, NULL, 0u);
}
int32_t artery_cef_navigate(const uint8_t *url, uint64_t len) {
    if (!url || len == 0u) return -1;
    if (len >= ARTERY_CEF_PENDING_MAX) return -2;
    if (!artery_cef_dispatch_ui(ARTERY_TASK_NAVIGATE, 0u, 0, 0, 0, 0, 0u, url, len)) {
        g_cef.last_error = -3;
        return -3;
    }
    return 0;
}
void artery_cef_go_back(void) {
    (void)artery_cef_dispatch_ui(ARTERY_TASK_GO_BACK, 0u, 0, 0, 0, 0, 0u, NULL, 0u);
}
void artery_cef_go_forward(void) {
    (void)artery_cef_dispatch_ui(ARTERY_TASK_GO_FORWARD, 0u, 0, 0, 0, 0, 0u, NULL, 0u);
}
void artery_cef_reload(void) {
    (void)artery_cef_dispatch_ui(ARTERY_TASK_RELOAD, 0u, 0, 0, 0, 0, 0u, NULL, 0u);
}
void artery_cef_set_bounds(int32_t x, int32_t y, int32_t w, int32_t h) {
    (void)artery_cef_dispatch_ui(ARTERY_TASK_SET_BOUNDS, 0u, x, y, w, h, 0u, NULL, 0u);
}
void artery_cef_set_visible(uint32_t v) {
    (void)artery_cef_dispatch_ui(ARTERY_TASK_SET_VISIBLE, 0u, 0, 0, 0, 0, v ? 1u : 0u, NULL, 0u);
}

static int32_t find_slot_by_bid_locked(int bid) {
    for (uint32_t i = 0u; i < ARTERY_CEF_MAX_TABS; i++) {
        ArteryCefTab *t = &g_cef.tabs[i];
        if (t->used && !t->closing && t->browser_id == bid) return (int32_t)i;
    }
    return -1;
}

void artery_cef_update_tab_host(int browser_id, const cef_string_t *url) {
    char host[ARTERY_CEF_HOST_MAX];
    (void)artery_cef_extract_host_cef_str(url, host);
    AcquireSRWLockExclusive(&g_cef.tab_lock);
    int32_t idx = find_slot_by_bid_locked(browser_id);
    if (idx >= 0) {
        ArteryCefTab *t = &g_cef.tabs[(uint32_t)idx];
        memcpy(t->page_host, host, strlen(host) + 1u);
        t->host_allowlisted = (host[0] != '\0') ? artery_cef_is_host_allowlisted(host) : 0u;
    }
    ReleaseSRWLockExclusive(&g_cef.tab_lock);
}

uint32_t artery_cef_lookup_tab_host(int browser_id, char out_host[ARTERY_CEF_HOST_MAX], uint32_t *allow_out) {
    out_host[0] = '\0'; if (allow_out) *allow_out = 0u;
    AcquireSRWLockShared(&g_cef.tab_lock);
    int32_t idx = find_slot_by_bid_locked(browser_id);
    uint32_t found = (idx >= 0 && g_cef.tabs[(uint32_t)idx].browser) ? 1u : 0u;
    if (found) {
        ArteryCefTab *t = &g_cef.tabs[(uint32_t)idx];
        if (allow_out) *allow_out = t->host_allowlisted;
        if (t->page_host[0] != '\0') memcpy(out_host, t->page_host, strlen(t->page_host) + 1u);
    }
    ReleaseSRWLockShared(&g_cef.tab_lock);
    return found;
}

void artery_cef_refresh_tab_allowlists(void) {
    AcquireSRWLockExclusive(&g_cef.tab_lock);
    for (uint32_t i = 0u; i < ARTERY_CEF_MAX_TABS; i++) {
        ArteryCefTab *t = &g_cef.tabs[i];
        if (t->used && !t->closing && t->page_host[0] != '\0')
            t->host_allowlisted = artery_cef_is_host_allowlisted(t->page_host);
    }
    ReleaseSRWLockExclusive(&g_cef.tab_lock);
}

void artery_cef_schedule_pump(int64_t delay_ms) {
    if (!InterlockedCompareExchange(&g_cef.initialized, 0, 0) &&
        InterlockedCompareExchange(&g_cef.shutting_down, 0, 0)) return;
    int64_t clamped = delay_ms;
    if (clamped < 0) clamped = 0;
    if (clamped > 120) clamped = 120;
    LONGLONG due = (LONGLONG)GetTickCount64() + (LONGLONG)clamped;
    for (;;) {
        LONGLONG cur = InterlockedCompareExchange64(&g_cef.next_pump_ms, 0, 0);
        if (cur > 0 && cur <= due) return;
        if (InterlockedCompareExchange64(&g_cef.next_pump_ms, due, cur) == cur) return;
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
    InterlockedExchange64(&g_cef.next_pump_ms, 0);
    InterlockedExchange64(&g_cef.last_pump_ms, (LONGLONG)GetTickCount64());
    artery_cef_drain_deferred_closes();
    if (g_cef.fn.do_message_loop_work) g_cef.fn.do_message_loop_work();
}
