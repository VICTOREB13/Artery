#include "artery_wv2.h"

/* Local static GUIDs (WebView2 SDK 1.0.4443.33) to avoid external IID_* refs. */
static const GUID k_iid_unknown = {0x00000000,0x0000,0x0000,{0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}};
static const GUID k_iid_env_done = {0x4e8a3389,0xc9d8,0x4bd2,{0xb6,0xb5,0x12,0x4f,0xee,0x6c,0xc1,0x4d}};
static const GUID k_iid_ctrl_done = {0x6c4819f3,0xc9b7,0x4260,{0x81,0x27,0xc9,0xf5,0xbd,0xe7,0xf6,0x8c}};
static const GUID k_iid_nav_start = {0x9adbe429,0xf36d,0x432b,{0x9d,0xdc,0xf8,0x88,0x1f,0xbd,0x76,0xe3}};
static const GUID k_iid_nav_done = {0xd33a35bf,0x1c49,0x4f98,{0x93,0xab,0x00,0x6e,0x05,0x33,0xfe,0x1c}};
static const GUID k_iid_src_chg = {0x3c067f9f,0x5388,0x4772,{0x8b,0x48,0x79,0xf7,0xef,0x1a,0xb3,0x7c}};
static const GUID k_iid_title_chg = {0xf5f2b923,0x953e,0x4042,{0x9f,0x95,0xf3,0xa1,0x18,0xe1,0xaf,0xd4}};
static const GUID k_iid_hist_chg = {0xc79a420c,0xefd9,0x4058,{0x92,0x95,0x3e,0x8b,0x4b,0xca,0xb6,0x45}};
static const GUID k_iid_accel = {0xb29c7e28,0xfa79,0x41a8,{0x8e,0x44,0x65,0x81,0x1c,0x76,0xdc,0xb2}};

typedef struct TabHandlerCtx { uint32_t slot; uint32_t tab_gen; uint32_t env_gen; } TabHandlerCtx;

static HRESULT handler_qi(void *self, REFIID riid, const GUID *expected, void **ppv) {
    if (!ppv) return E_POINTER;
    *ppv = NULL;
    if (!riid) return E_INVALIDARG;
    if (IsEqualGUID(riid, &k_iid_unknown) || IsEqualGUID(riid, expected)) { *ppv = self; return S_OK; }
    return E_NOINTERFACE;
}

static uint32_t is_env_stale(uint32_t env_gen) {
    return (g_wv2.shutting_down != 0u || env_gen != g_wv2.generation) ? 1u : 0u;
}

static uint32_t is_tab_stale(TabHandlerCtx ctx) {
    if (is_env_stale(ctx.env_gen) || ctx.slot >= ARTERY_WV2_MAX_TABS) return 1u;
    const ArteryWv2Tab *tab = &g_wv2.tabs[ctx.slot];
    return (!tab->used || tab->gen != ctx.tab_gen) ? 1u : 0u;
}

static uint32_t is_active_slot(uint32_t slot) {
    return (g_wv2.has_active != 0u && g_wv2.active_slot == slot) ? 1u : 0u;
}

static uint32_t should_forward_accel(UINT vk, uint32_t mods) {
    if (mods == ARTERY_WV2_MOD_CTRL) {
        return (vk == 'K' || vk == 'L' || vk == 'T' || vk == 'W' || vk == 'B' || vk == 'R') ? 1u : 0u;
    }
    if (mods == ARTERY_WV2_MOD_ALT) {
        return (vk == VK_LEFT || vk == VK_RIGHT || vk == VK_HOME) ? 1u : 0u;
    }
    return (mods == 0u && vk == VK_F5) ? 1u : 0u;
}

#define DEFINE_HANDLER(PREFIX, STRUCT, IFACE, CTX_TYPE, IID_REF)                        \
    typedef struct STRUCT { IFACE iface; CTX_TYPE ctx; } STRUCT;                        \
    static HRESULT STDMETHODCALLTYPE PREFIX##_qi(IFACE *T, REFIID r, void **p) {        \
        return handler_qi(T, r, &(IID_REF), p);                                         \
    }                                                                                   \
    static ULONG STDMETHODCALLTYPE PREFIX##_addref(IFACE *T) { (void)T; return 1u; }    \
    static ULONG STDMETHODCALLTYPE PREFIX##_release(IFACE *T) { (void)T; return 1u; }

DEFINE_HANDLER(env, EnvH, ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler, uint32_t, k_iid_env_done)
DEFINE_HANDLER(ctrl, CtrlH, ICoreWebView2CreateCoreWebView2ControllerCompletedHandler, TabHandlerCtx, k_iid_ctrl_done)
DEFINE_HANDLER(nav_start, NavStartH, ICoreWebView2NavigationStartingEventHandler, TabHandlerCtx, k_iid_nav_start)
DEFINE_HANDLER(nav_done, NavDoneH, ICoreWebView2NavigationCompletedEventHandler, TabHandlerCtx, k_iid_nav_done)
DEFINE_HANDLER(src_chg, SrcChgH, ICoreWebView2SourceChangedEventHandler, TabHandlerCtx, k_iid_src_chg)
DEFINE_HANDLER(title_chg, TitleChgH, ICoreWebView2DocumentTitleChangedEventHandler, TabHandlerCtx, k_iid_title_chg)
DEFINE_HANDLER(hist_chg, HistChgH, ICoreWebView2HistoryChangedEventHandler, TabHandlerCtx, k_iid_hist_chg)
DEFINE_HANDLER(accel, AccelH, ICoreWebView2AcceleratorKeyPressedEventHandler, TabHandlerCtx, k_iid_accel)

typedef struct TabHandlers {
    CtrlH ctrl; NavStartH nav_start; NavDoneH nav_done;
    SrcChgH src_chg; TitleChgH title_chg; HistChgH hist_chg; AccelH accel;
} TabHandlers;

static EnvH g_env_h;
static TabHandlers g_tab_h[ARTERY_WV2_MAX_TABS];

static void push_and_free_uri(uint32_t kind, uint32_t flag, LPWSTR text) {
    if (text) {
        artery_wv2_push_wide_event(kind, flag, text);
        CoTaskMemFree(text);
    } else {
        artery_wv2_push_event(kind, flag, NULL, 0u);
    }
}

static HRESULT STDMETHODCALLTYPE nav_start_invoke(
    ICoreWebView2NavigationStartingEventHandler *This,
    ICoreWebView2 *sender, ICoreWebView2NavigationStartingEventArgs *args) {
    (void)sender;
    TabHandlerCtx ctx = ((NavStartH *)This)->ctx;
    if (is_tab_stale(ctx) || !is_active_slot(ctx.slot) || !args) return S_OK;
    LPWSTR uri = NULL;
    HRESULT hr = ICoreWebView2NavigationStartingEventArgs_get_Uri(args, &uri);
    push_and_free_uri(ARTERY_WV2_EVT_LOAD_STARTED, 0u, SUCCEEDED(hr) ? uri : NULL);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE nav_done_invoke(
    ICoreWebView2NavigationCompletedEventHandler *This,
    ICoreWebView2 *sender, ICoreWebView2NavigationCompletedEventArgs *args) {
    TabHandlerCtx ctx = ((NavDoneH *)This)->ctx;
    if (is_tab_stale(ctx) || !is_active_slot(ctx.slot) || !args) return S_OK;
    BOOL ok = FALSE;
    (void)ICoreWebView2NavigationCompletedEventArgs_get_IsSuccess(args, &ok);
    LPWSTR uri = NULL;
    HRESULT hr = sender ? ICoreWebView2_get_Source(sender, &uri) : E_FAIL;
    push_and_free_uri(ARTERY_WV2_EVT_LOAD_FINISHED, ok ? 1u : 0u, SUCCEEDED(hr) ? uri : NULL);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE src_chg_invoke(
    ICoreWebView2SourceChangedEventHandler *This,
    ICoreWebView2 *sender, ICoreWebView2SourceChangedEventArgs *args) {
    (void)args;
    TabHandlerCtx ctx = ((SrcChgH *)This)->ctx;
    if (is_tab_stale(ctx) || !is_active_slot(ctx.slot) || !sender) return S_OK;
    LPWSTR uri = NULL;
    if (SUCCEEDED(ICoreWebView2_get_Source(sender, &uri)) && uri) push_and_free_uri(ARTERY_WV2_EVT_URL_CHANGED, 0u, uri);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE title_chg_invoke(
    ICoreWebView2DocumentTitleChangedEventHandler *This, ICoreWebView2 *sender, IUnknown *args) {
    (void)args;
    TabHandlerCtx ctx = ((TitleChgH *)This)->ctx;
    if (is_tab_stale(ctx) || !is_active_slot(ctx.slot) || !sender) return S_OK;
    LPWSTR title = NULL;
    if (SUCCEEDED(ICoreWebView2_get_DocumentTitle(sender, &title)) && title) push_and_free_uri(ARTERY_WV2_EVT_TITLE_CHANGED, 0u, title);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE hist_chg_invoke(
    ICoreWebView2HistoryChangedEventHandler *This, ICoreWebView2 *sender, IUnknown *args) {
    (void)args;
    TabHandlerCtx ctx = ((HistChgH *)This)->ctx;
    if (is_tab_stale(ctx) || !is_active_slot(ctx.slot) || !sender) return S_OK;
    BOOL can_back = FALSE, can_fwd = FALSE;
    (void)ICoreWebView2_get_CanGoBack(sender, &can_back);
    (void)ICoreWebView2_get_CanGoForward(sender, &can_fwd);
    artery_wv2_push_event(ARTERY_WV2_EVT_HISTORY_CHANGED, (can_back ? 1u : 0u) | (can_fwd ? 2u : 0u), NULL, 0u);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE accel_invoke(
    ICoreWebView2AcceleratorKeyPressedEventHandler *This,
    ICoreWebView2Controller *sender, ICoreWebView2AcceleratorKeyPressedEventArgs *args) {
    (void)sender;
    if (is_tab_stale(((AccelH *)This)->ctx) || !args) return S_OK;
    COREWEBVIEW2_KEY_EVENT_KIND kind = COREWEBVIEW2_KEY_EVENT_KIND_KEY_UP;
    UINT vk = 0u;
    if (FAILED(ICoreWebView2AcceleratorKeyPressedEventArgs_get_KeyEventKind(args, &kind))) return S_OK;
    if (kind != COREWEBVIEW2_KEY_EVENT_KIND_KEY_DOWN && kind != COREWEBVIEW2_KEY_EVENT_KIND_SYSTEM_KEY_DOWN) return S_OK;
    if (FAILED(ICoreWebView2AcceleratorKeyPressedEventArgs_get_VirtualKey(args, &vk))) return S_OK;
    uint32_t mods = ((GetKeyState(VK_CONTROL) & 0x8000) ? ARTERY_WV2_MOD_CTRL : 0u)
                  | ((GetKeyState(VK_MENU)    & 0x8000) ? ARTERY_WV2_MOD_ALT  : 0u)
                  | ((GetKeyState(VK_SHIFT)   & 0x8000) ? ARTERY_WV2_MOD_SHIFT : 0u);
    if (should_forward_accel(vk, mods)) {
        uint32_t flag = ((uint32_t)vk & 0xFFFFu) | ((mods & 0xFFFFu) << 16u);
        artery_wv2_push_event(ARTERY_WV2_EVT_ACCELERATOR, flag, NULL, 0u);
        (void)ICoreWebView2AcceleratorKeyPressedEventArgs_put_Handled(args, TRUE);
    }
    return S_OK;
}

#define ADD_TOK(FN, OBJ, HANDLER, TOK, FLAG) do { if (SUCCEEDED(FN(OBJ, HANDLER, &(TOK)))) FLAG = 1u; } while (0)
#define REM_TOK(FN, OBJ, TOK, FLAG) do { if (FLAG) { (void)FN(OBJ, TOK); FLAG = 0u; } } while (0)

static void register_tab_handlers(ArteryWv2Tab *tab, TabHandlers *th, TabHandlerCtx ctx) {
    th->nav_start.ctx = ctx; th->nav_done.ctx = ctx; th->src_chg.ctx = ctx;
    th->title_chg.ctx = ctx; th->hist_chg.ctx = ctx; th->accel.ctx = ctx;
    ADD_TOK(ICoreWebView2_add_NavigationStarting, tab->webview, &th->nav_start.iface, tab->tok_nav_starting, tab->has_tok_nav_starting);
    ADD_TOK(ICoreWebView2_add_NavigationCompleted, tab->webview, &th->nav_done.iface, tab->tok_nav_completed, tab->has_tok_nav_completed);
    ADD_TOK(ICoreWebView2_add_SourceChanged, tab->webview, &th->src_chg.iface, tab->tok_source_changed, tab->has_tok_source_changed);
    ADD_TOK(ICoreWebView2_add_DocumentTitleChanged, tab->webview, &th->title_chg.iface, tab->tok_title_changed, tab->has_tok_title_changed);
    ADD_TOK(ICoreWebView2_add_HistoryChanged, tab->webview, &th->hist_chg.iface, tab->tok_history_changed, tab->has_tok_history_changed);
    ADD_TOK(ICoreWebView2Controller_add_AcceleratorKeyPressed, tab->controller, &th->accel.iface, tab->tok_accel, tab->has_tok_accel);
}

void artery_wv2_com_remove_tab_handlers(ArteryWv2Tab *tab) {
    if (!tab) return;
    if (tab->webview) {
        REM_TOK(ICoreWebView2_remove_NavigationStarting, tab->webview, tab->tok_nav_starting, tab->has_tok_nav_starting);
        REM_TOK(ICoreWebView2_remove_NavigationCompleted, tab->webview, tab->tok_nav_completed, tab->has_tok_nav_completed);
        REM_TOK(ICoreWebView2_remove_SourceChanged, tab->webview, tab->tok_source_changed, tab->has_tok_source_changed);
        REM_TOK(ICoreWebView2_remove_DocumentTitleChanged, tab->webview, tab->tok_title_changed, tab->has_tok_title_changed);
        REM_TOK(ICoreWebView2_remove_HistoryChanged, tab->webview, tab->tok_history_changed, tab->has_tok_history_changed);
        artery_wv2_detach_tracker_filter(tab);
    }
    if (tab->controller) REM_TOK(ICoreWebView2Controller_remove_AcceleratorKeyPressed, tab->controller, tab->tok_accel, tab->has_tok_accel);
}

static HRESULT STDMETHODCALLTYPE ctrl_invoke(
    ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *This,
    HRESULT error_code, ICoreWebView2Controller *result) {
    TabHandlerCtx ctx = ((CtrlH *)This)->ctx;
    if (is_tab_stale(ctx)) return S_OK;
    ArteryWv2Tab *tab = &g_wv2.tabs[ctx.slot];
    tab->ctrl_pending = 0u;
    if (FAILED(error_code) || !result) {
        artery_wv2_push_init_failed(FAILED(error_code) ? error_code : E_POINTER, "ctrl_completed");
        return S_OK;
    }
    (void)ICoreWebView2Controller_AddRef(result);
    tab->controller = result;
    ICoreWebView2 *webview = NULL;
    HRESULT hr = ICoreWebView2Controller_get_CoreWebView2(result, &webview);
    if (FAILED(hr) || !webview) {
        (void)ICoreWebView2Controller_Close(result);
        (void)ICoreWebView2Controller_Release(result);
        tab->controller = NULL;
        artery_wv2_push_init_failed(FAILED(hr) ? hr : E_FAIL, "get_core_webview2");
        return S_OK;
    }
    tab->webview = webview;
    g_wv2.last_hr = S_OK;
    register_tab_handlers(tab, &g_tab_h[ctx.slot], ctx);
    artery_wv2_attach_tracker_filter(tab, ctx.slot, ctx.tab_gen, ctx.env_gen);
    artery_wv2_apply_memory_target(webview, is_active_slot(ctx.slot) ? 0u : 1u);
    artery_wv2_apply_tab_bounds_visibility(tab, is_active_slot(ctx.slot));
    artery_wv2_flush_tab_pending_url(tab);
    artery_wv2_push_event(ARTERY_WV2_EVT_READY, 0u, NULL, 0u);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE env_invoke(
    ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *This,
    HRESULT error_code, ICoreWebView2Environment *result) {
    if (is_env_stale(((EnvH *)This)->ctx)) return S_OK;
    g_wv2.env_pending = 0u;
    if (FAILED(error_code) || !result) {
        artery_wv2_push_init_failed(FAILED(error_code) ? error_code : E_POINTER, "env_completed");
        return S_OK;
    }
    (void)ICoreWebView2Environment_AddRef(result);
    g_wv2.env = result;
    for (uint32_t i = 0u; i < ARTERY_WV2_MAX_TABS; i++) {
        ArteryWv2Tab *t = &g_wv2.tabs[i];
        if (t->used && t->child_hwnd && !t->controller && !t->ctrl_pending) {
            HRESULT hr = artery_wv2_com_create_controller(i);
            if (FAILED(hr)) artery_wv2_push_init_failed(hr, "create_ctrl");
        }
    }
    return S_OK;
}

static ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandlerVtbl k_env_vtbl = { env_qi, env_addref, env_release, env_invoke };
static ICoreWebView2CreateCoreWebView2ControllerCompletedHandlerVtbl k_ctrl_vtbl = { ctrl_qi, ctrl_addref, ctrl_release, ctrl_invoke };
static ICoreWebView2NavigationStartingEventHandlerVtbl k_nav_start_vtbl = { nav_start_qi, nav_start_addref, nav_start_release, nav_start_invoke };
static ICoreWebView2NavigationCompletedEventHandlerVtbl k_nav_done_vtbl = { nav_done_qi, nav_done_addref, nav_done_release, nav_done_invoke };
static ICoreWebView2SourceChangedEventHandlerVtbl k_src_chg_vtbl = { src_chg_qi, src_chg_addref, src_chg_release, src_chg_invoke };
static ICoreWebView2DocumentTitleChangedEventHandlerVtbl k_title_chg_vtbl = { title_chg_qi, title_chg_addref, title_chg_release, title_chg_invoke };
static ICoreWebView2HistoryChangedEventHandlerVtbl k_hist_chg_vtbl = { hist_chg_qi, hist_chg_addref, hist_chg_release, hist_chg_invoke };
static ICoreWebView2AcceleratorKeyPressedEventHandlerVtbl k_accel_vtbl = { accel_qi, accel_addref, accel_release, accel_invoke };

HRESULT artery_wv2_com_create_controller(uint32_t slot_idx) {
    if (slot_idx >= ARTERY_WV2_MAX_TABS || !g_wv2.env) return E_INVALIDARG;
    ArteryWv2Tab *tab = &g_wv2.tabs[slot_idx];
    if (!tab->used || !tab->child_hwnd) return E_INVALIDARG;
    TabHandlers *th = &g_tab_h[slot_idx];
    th->ctrl.iface.lpVtbl = &k_ctrl_vtbl; th->nav_start.iface.lpVtbl = &k_nav_start_vtbl;
    th->nav_done.iface.lpVtbl = &k_nav_done_vtbl; th->src_chg.iface.lpVtbl = &k_src_chg_vtbl;
    th->title_chg.iface.lpVtbl = &k_title_chg_vtbl; th->hist_chg.iface.lpVtbl = &k_hist_chg_vtbl;
    th->accel.iface.lpVtbl = &k_accel_vtbl;
    th->ctrl.ctx = (TabHandlerCtx){ .slot = slot_idx, .tab_gen = tab->gen, .env_gen = g_wv2.generation };
    tab->ctrl_pending = 1u;
    HRESULT hr = ICoreWebView2Environment_CreateCoreWebView2Controller(g_wv2.env, tab->child_hwnd, &th->ctrl.iface);
    if (FAILED(hr)) tab->ctrl_pending = 0u;
    return hr;
}

HRESULT artery_wv2_com_start_env(PCWSTR user_data_folder, uint32_t env_gen) {
    WCHAR rt_dir[1024];
    uint32_t found = artery_wv2_detect_runtime_dir(rt_dir, 1024u);
    g_env_h.iface.lpVtbl = &k_env_vtbl;
    g_env_h.ctx = env_gen;
    return g_wv2.create_env_fn(found ? rt_dir : NULL, user_data_folder, artery_wv2_env_options(), &g_env_h.iface);
}
