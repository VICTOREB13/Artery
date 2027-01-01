#include "artery_cef.h"
#include <string.h>

typedef struct CefTabLifeSpan {
    cef_life_span_handler_t handler;
    uint32_t                slot;
    uint32_t                gen;
} CefTabLifeSpan;

typedef struct CefTabClient {
    cef_client_t   client;
    CefTabLifeSpan life;
} CefTabClient;

static void CEF_CALLBACK ref_add(cef_base_ref_counted_t *s) { (void)s; }
static int  CEF_CALLBACK ref_rel(cef_base_ref_counted_t *s) { (void)s; return 0; }
static int  CEF_CALLBACK ref_one(cef_base_ref_counted_t *s) { (void)s; return 1; }
static int  CEF_CALLBACK ref_any(cef_base_ref_counted_t *s) { (void)s; return 1; }

static void init_base(cef_base_ref_counted_t *b, size_t sz) {
    b->size = sz;
    b->add_ref = ref_add;
    b->release = ref_rel;
    b->has_one_ref = ref_one;
    b->has_at_least_one_ref = ref_any;
}

static void ascii_to_cef_buf(const char *src, char16_t *dst, size_t cap, cef_string_t *out) {
    size_t n = 0u;
    if (src) {
        while (src[n] != '\0' && n < cap) { dst[n] = (char16_t)(uint8_t)src[n]; n++; }
    }
    out->str = dst;
    out->length = n;
    out->dtor = NULL;
}

static void cmd_sw(cef_command_line_t *cmd, const char *name, const char *val) {
    char16_t nb[128], vb[256];
    cef_string_t ns, vs;
    ascii_to_cef_buf(name, nb, 128u, &ns);
    if (val) {
        ascii_to_cef_buf(val, vb, 256u, &vs);
        cmd->append_switch_with_value(cmd, &ns, &vs);
    } else {
        cmd->append_switch(cmd, &ns);
    }
}

static void CEF_CALLBACK app_on_before_cmd(cef_app_t *self, const cef_string_t *proc_type,
                                           cef_command_line_t *cmd) {
    (void)self;
    if (!cmd || (proc_type && proc_type->length > 0u)) return;
    cmd_sw(cmd, "disable-background-networking", NULL);
    cmd_sw(cmd, "disable-component-update", NULL);
    cmd_sw(cmd, "disable-default-apps", NULL);
    cmd_sw(cmd, "disable-sync", NULL);
    cmd_sw(cmd, "disable-breakpad", NULL);
    cmd_sw(cmd, "disable-crash-reporter", NULL);
    cmd_sw(cmd, "disable-domain-reliability", NULL);
    cmd_sw(cmd, "disable-features",
           "Translate,OptimizationHints,MediaRouter,CalculateNativeWinOcclusion,"
           "InterestFeedContentSuggestions");
    cmd_sw(cmd, "enable-smooth-scrolling", NULL);
    cmd_sw(cmd, "enable-gpu-rasterization", NULL);
    cmd_sw(cmd, "enable-accelerated-2d-canvas", NULL);
    cmd_sw(cmd, "disk-cache-size", "268435456");
    if (g_cef.eco_profile != 0u) {
        cmd_sw(cmd, "renderer-process-limit", "2");
    } else {
        cmd_sw(cmd, "renderer-process-limit", "4");
    }
}

static void CEF_CALLBACK bph_on_schedule_pump_work(cef_browser_process_handler_t *self,
                                                   int64_t delay_ms) {
    (void)self;
    artery_cef_schedule_pump(delay_ms);
}

static cef_browser_process_handler_t g_bph;

static cef_browser_process_handler_t *CEF_CALLBACK app_get_bph(cef_app_t *self) {
    (void)self;
    return &g_bph;
}

static void CEF_CALLBACK ls_on_after_created(cef_life_span_handler_t *self, cef_browser_t *browser) {
    CefTabLifeSpan *ls = (CefTabLifeSpan *)self;
    artery_cef_on_browser_created(ls->slot, ls->gen, browser);
}

static int CEF_CALLBACK ls_do_close(cef_life_span_handler_t *self, cef_browser_t *browser) {
    (void)self;
    if (artery_cef_osr_enabled()) return 0;
    if (browser) {
        cef_browser_host_t *host = browser->get_host(browser);
        if (host) {
            HWND hwnd = host->get_window_handle(host);
            host->base.release(&host->base);
            if (hwnd && IsWindow(hwnd)) DestroyWindow(hwnd);
        }
    }
    return 1;
}

static void CEF_CALLBACK ls_on_before_close(cef_life_span_handler_t *self, cef_browser_t *browser) {
    CefTabLifeSpan *ls = (CefTabLifeSpan *)self;
    artery_cef_on_browser_closing(ls->slot, ls->gen, browser);
}

static void CEF_CALLBACK load_on_state_change(cef_load_handler_t *self, cef_browser_t *browser,
                                              int is_loading, int can_back, int can_fwd) {
    (void)self;
    if (!artery_cef_is_active_browser(browser)) return;
    uint32_t hflag = (can_back ? 1u : 0u) | (can_fwd ? 2u : 0u);
    artery_cef_push_event(ARTERY_CEF_EVT_HISTORY_CHANGED, hflag, NULL, 0u);
    if (is_loading) {
        artery_cef_push_event(ARTERY_CEF_EVT_LOAD_STARTED, 0u, NULL, 0u);
    } else {
        artery_cef_push_event(ARTERY_CEF_EVT_LOAD_FINISHED, 1u, NULL, 0u);
    }
}

static void CEF_CALLBACK disp_on_address(cef_display_handler_t *self, cef_browser_t *browser,
                                         cef_frame_t *frame, const cef_string_t *url) {
    (void)self;
    if (!frame || !frame->is_main(frame) || !browser) return;
    artery_cef_update_tab_host(browser->get_identifier(browser), url);
    if (!artery_cef_is_active_browser(browser)) return;
    artery_cef_push_cef_str_event(ARTERY_CEF_EVT_URL_CHANGED, 0u, url);
}

static void CEF_CALLBACK disp_on_title(cef_display_handler_t *self, cef_browser_t *browser,
                                       const cef_string_t *title) {
    (void)self;
    if (!artery_cef_is_active_browser(browser)) return;
    artery_cef_push_cef_str_event(ARTERY_CEF_EVT_TITLE_CHANGED, 0u, title);
}

static void CEF_CALLBACK disp_on_favicon(cef_display_handler_t *self, cef_browser_t *browser,
                                         cef_string_list_t icon_urls) {
    (void)self;
    if (!browser) return;
    int bid = browser->get_identifier(browser);
    if (!icon_urls || !g_cef.fn.str_list_size || !g_cef.fn.str_list_value ||
        !g_cef.fn.utf16_clear || g_cef.fn.str_list_size(icon_urls) == 0u) {
        artery_cef_update_tab_favicon(bid, NULL);
        return;
    }
    cef_string_t val = { 0 };
    if (g_cef.fn.str_list_value(icon_urls, 0u, &val)) {
        artery_cef_update_tab_favicon(bid, &val);
        g_cef.fn.utf16_clear(&val);
    } else {
        artery_cef_update_tab_favicon(bid, NULL);
    }
}

static cef_return_value_t CEF_CALLBACK rrh_on_before_load(
    cef_resource_request_handler_t *self, cef_browser_t *browser, cef_frame_t *frame,
    cef_request_t *request, cef_callback_t *callback) {
    (void)self;
    (void)frame;
    (void)callback;
    if (InterlockedCompareExchange(&g_cef.tracker_blocking, 0, 0) == 0 ||
        InterlockedCompareExchange(&g_cef.blocklist_count, 0, 0) == 0 ||
        !request || !g_cef.fn.userfree_utf16_free) {
        return RV_CONTINUE;
    }
    char page_host[ARTERY_CEF_HOST_MAX];
    page_host[0] = '\0';
    uint32_t allowlisted = 0u;
    if (browser) {
        (void)artery_cef_lookup_tab_host(browser->get_identifier(browser), page_host, &allowlisted);
        if (allowlisted != 0u) return RV_CONTINUE;
    }
    cef_string_userfree_utf16_t req_url = request->get_url(request);
    uint32_t blocked = artery_cef_is_blocked_host_str(req_url, page_host);
    if (req_url) g_cef.fn.userfree_utf16_free(req_url);
    if (blocked) {
        (void)InterlockedIncrement64(&g_cef.blocked_count);
        return RV_CANCEL;
    }
    return RV_CONTINUE;
}

static cef_resource_request_handler_t g_rrh;

static cef_resource_request_handler_t *CEF_CALLBACK req_get_rrh(
    cef_request_handler_t *self, cef_browser_t *browser, cef_frame_t *frame,
    cef_request_t *request, int is_nav, int is_dl,
    const cef_string_t *initiator, int *disable_default) {
    (void)self; (void)browser; (void)frame; (void)request;
    (void)is_nav; (void)is_dl; (void)initiator; (void)disable_default;
    return &g_rrh;
}

static uint32_t cef_should_forward_accel(int vk, uint32_t mods) {
    if (mods == ARTERY_CEF_MOD_CTRL) {
        return (vk == 'K' || vk == 'L' || vk == 'T' || vk == 'W' || vk == 'B' || vk == 'R') ? 1u : 0u;
    }
    if (mods == ARTERY_CEF_MOD_ALT) {
        return (vk == VK_LEFT || vk == VK_RIGHT || vk == VK_HOME) ? 1u : 0u;
    }
    return (mods == 0u && vk == VK_F5) ? 1u : 0u;
}

static int CEF_CALLBACK kb_on_pre_key(cef_keyboard_handler_t *self, cef_browser_t *browser,
                                      const cef_key_event_t *evt, cef_event_handle_t os_evt,
                                      int *is_shortcut) {
    (void)self; (void)browser; (void)os_evt; (void)is_shortcut;
    if (!evt || (evt->type != KEYEVENT_RAWKEYDOWN && evt->type != KEYEVENT_KEYDOWN)) return 0;
    uint32_t mods = ((evt->modifiers & EVENTFLAG_CONTROL_DOWN) ? ARTERY_CEF_MOD_CTRL : 0u)
                  | ((evt->modifiers & EVENTFLAG_ALT_DOWN)     ? ARTERY_CEF_MOD_ALT  : 0u)
                  | ((evt->modifiers & EVENTFLAG_SHIFT_DOWN)   ? ARTERY_CEF_MOD_SHIFT : 0u);
    if (cef_should_forward_accel(evt->windows_key_code, mods)) {
        uint32_t flag = ((uint32_t)evt->windows_key_code & 0xFFFFu) | ((mods & 0xFFFFu) << 16u);
        artery_cef_push_event(ARTERY_CEF_EVT_ACCELERATOR, flag, NULL, 0u);
        return 1;
    }
    return 0;
}

static cef_app_t              g_app;
static cef_load_handler_t     g_load;
static cef_display_handler_t  g_display;
static cef_request_handler_t  g_request;
static cef_keyboard_handler_t g_keyboard;
static CefTabClient           g_clients[ARTERY_CEF_MAX_TABS];

static cef_life_span_handler_t *CEF_CALLBACK cli_get_life(cef_client_t *self) {
    return &((CefTabClient *)self)->life.handler;
}
static cef_load_handler_t *CEF_CALLBACK cli_get_load(cef_client_t *s) { (void)s; return &g_load; }
static cef_display_handler_t *CEF_CALLBACK cli_get_disp(cef_client_t *s) { (void)s; return &g_display; }
static cef_request_handler_t *CEF_CALLBACK cli_get_req(cef_client_t *s) { (void)s; return &g_request; }
static cef_keyboard_handler_t *CEF_CALLBACK cli_get_kb(cef_client_t *s) { (void)s; return &g_keyboard; }
static cef_render_handler_t *CEF_CALLBACK cli_get_render_handler(cef_client_t *s) { (void)s; return artery_cef_get_render_handler(); }

void artery_cef_init_handlers(void) {
    memset(&g_bph, 0, sizeof(g_bph));
    init_base(&g_bph.base, sizeof(g_bph));
    g_bph.on_schedule_message_pump_work = bph_on_schedule_pump_work;

    memset(&g_app, 0, sizeof(g_app));
    init_base(&g_app.base, sizeof(g_app));
    g_app.on_before_command_line_processing = app_on_before_cmd;
    g_app.get_browser_process_handler = app_get_bph;

    memset(&g_load, 0, sizeof(g_load));
    init_base(&g_load.base, sizeof(g_load));
    g_load.on_loading_state_change = load_on_state_change;

    memset(&g_display, 0, sizeof(g_display));
    init_base(&g_display.base, sizeof(g_display));
    g_display.on_address_change = disp_on_address;
    g_display.on_title_change = disp_on_title;
    g_display.on_favicon_urlchange = disp_on_favicon;

    memset(&g_rrh, 0, sizeof(g_rrh));
    init_base(&g_rrh.base, sizeof(g_rrh));
    g_rrh.on_before_resource_load = rrh_on_before_load;

    memset(&g_request, 0, sizeof(g_request));
    init_base(&g_request.base, sizeof(g_request));
    g_request.get_resource_request_handler = req_get_rrh;

    memset(&g_keyboard, 0, sizeof(g_keyboard));
    init_base(&g_keyboard.base, sizeof(g_keyboard));
    g_keyboard.on_pre_key_event = kb_on_pre_key;

    memset(g_clients, 0, sizeof(g_clients));
    for (uint32_t i = 0u; i < ARTERY_CEF_MAX_TABS; i++) {
        init_base(&g_clients[i].client.base, sizeof(cef_client_t));
        g_clients[i].client.get_life_span_handler = cli_get_life;
        g_clients[i].client.get_load_handler = cli_get_load;
        g_clients[i].client.get_display_handler = cli_get_disp;
        g_clients[i].client.get_request_handler = cli_get_req;
        g_clients[i].client.get_keyboard_handler = cli_get_kb;
        g_clients[i].client.get_render_handler = artery_cef_osr_enabled() ? cli_get_render_handler : NULL;

        init_base(&g_clients[i].life.handler.base, sizeof(cef_life_span_handler_t));
        g_clients[i].life.handler.on_after_created = ls_on_after_created;
        g_clients[i].life.handler.do_close = ls_do_close;
        g_clients[i].life.handler.on_before_close = ls_on_before_close;
        g_clients[i].life.slot = i;
    }
}

cef_app_t *artery_cef_get_app(void) { return &g_app; }

cef_client_t *artery_cef_get_tab_client(uint32_t slot, uint32_t gen) {
    if (slot >= ARTERY_CEF_MAX_TABS) return NULL;
    g_clients[slot].life.slot = slot;
    g_clients[slot].life.gen = gen;
    g_clients[slot].client.get_render_handler = artery_cef_osr_enabled() ? cli_get_render_handler : NULL;
    return &g_clients[slot].client;
}
