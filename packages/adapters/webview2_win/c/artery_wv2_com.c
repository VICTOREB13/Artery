#include "artery_wv2.h"

/* Local static GUIDs (WebView2 SDK 1.0.4443.33) to avoid external IID_* refs. */
static const GUID k_iid_unknown = {
    0x00000000, 0x0000, 0x0000, {0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}
};
static const GUID k_iid_env_completed = {
    0x4e8a3389, 0xc9d8, 0x4bd2, {0xb6, 0xb5, 0x12, 0x4f, 0xee, 0x6c, 0xc1, 0x4d}
};
static const GUID k_iid_ctrl_completed = {
    0x6c4819f3, 0xc9b7, 0x4260, {0x81, 0x27, 0xc9, 0xf5, 0xbd, 0xe7, 0xf6, 0x8c}
};
static const GUID k_iid_nav_starting = {
    0x9adbe429, 0xf36d, 0x432b, {0x9d, 0xdc, 0xf8, 0x88, 0x1f, 0xbd, 0x76, 0xe3}
};
static const GUID k_iid_nav_completed = {
    0xd33a35bf, 0x1c49, 0x4f98, {0x93, 0xab, 0x00, 0x6e, 0x05, 0x33, 0xfe, 0x1c}
};
static const GUID k_iid_source_changed = {
    0x3c067f9f, 0x5388, 0x4772, {0x8b, 0x48, 0x79, 0xf7, 0xef, 0x1a, 0xb3, 0x7c}
};
static const GUID k_iid_title_changed = {
    0xf5f2b923, 0x953e, 0x4042, {0x9f, 0x95, 0xf3, 0xa1, 0x18, 0xe1, 0xaf, 0xd4}
};
static const GUID k_iid_history_changed = {
    0xc79a420c, 0xefd9, 0x4058, {0x92, 0x95, 0x3e, 0x8b, 0x4b, 0xca, 0xb6, 0x45}
};

static HRESULT handler_qi(void *self, REFIID riid, const GUID *expected, void **ppv) {
    if (!ppv) return E_POINTER;
    *ppv = NULL;
    if (!riid) return E_INVALIDARG;
    if (IsEqualGUID(riid, &k_iid_unknown) || IsEqualGUID(riid, expected)) {
        *ppv = self;
        return S_OK;
    }
    return E_NOINTERFACE;
}

static uint32_t is_stale(uint32_t gen) {
    return (g_wv2.shutting_down != 0u || gen != g_wv2.generation) ? 1u : 0u;
}

#define DEFINE_HANDLER(PREFIX, STRUCT, IFACE, IID_REF)                           \
    typedef struct STRUCT { IFACE iface; uint32_t gen; } STRUCT;                 \
    static STRUCT g_##PREFIX##_h;                                                \
    static HRESULT STDMETHODCALLTYPE PREFIX##_qi(                                \
        IFACE *This, REFIID riid, void **ppv) {                                  \
        return handler_qi(This, riid, &(IID_REF), ppv);                          \
    }                                                                            \
    static ULONG STDMETHODCALLTYPE PREFIX##_addref(IFACE *This) {                \
        (void)This; return 1u;                                                   \
    }                                                                            \
    static ULONG STDMETHODCALLTYPE PREFIX##_release(IFACE *This) {               \
        (void)This; return 1u;                                                   \
    }

DEFINE_HANDLER(env, EnvH, ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler, k_iid_env_completed)
DEFINE_HANDLER(ctrl, CtrlH, ICoreWebView2CreateCoreWebView2ControllerCompletedHandler, k_iid_ctrl_completed)
DEFINE_HANDLER(nav_start, NavStartH, ICoreWebView2NavigationStartingEventHandler, k_iid_nav_starting)
DEFINE_HANDLER(nav_done, NavDoneH, ICoreWebView2NavigationCompletedEventHandler, k_iid_nav_completed)
DEFINE_HANDLER(src_chg, SrcChgH, ICoreWebView2SourceChangedEventHandler, k_iid_source_changed)
DEFINE_HANDLER(title_chg, TitleChgH, ICoreWebView2DocumentTitleChangedEventHandler, k_iid_title_changed)
DEFINE_HANDLER(hist_chg, HistChgH, ICoreWebView2HistoryChangedEventHandler, k_iid_history_changed)

static HRESULT STDMETHODCALLTYPE nav_start_invoke(
    ICoreWebView2NavigationStartingEventHandler *This,
    ICoreWebView2 *sender, ICoreWebView2NavigationStartingEventArgs *args) {
    (void)sender;
    if (is_stale(((NavStartH *)This)->gen) || !args) return S_OK;
    LPWSTR uri = NULL;
    if (SUCCEEDED(ICoreWebView2NavigationStartingEventArgs_get_Uri(args, &uri)) && uri) {
        artery_wv2_push_wide_event(ARTERY_WV2_EVT_LOAD_STARTED, 0u, uri);
        CoTaskMemFree(uri);
    } else {
        artery_wv2_push_event(ARTERY_WV2_EVT_LOAD_STARTED, 0u, NULL, 0u);
    }
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE nav_done_invoke(
    ICoreWebView2NavigationCompletedEventHandler *This,
    ICoreWebView2 *sender, ICoreWebView2NavigationCompletedEventArgs *args) {
    if (is_stale(((NavDoneH *)This)->gen) || !args) return S_OK;
    BOOL ok = FALSE;
    (void)ICoreWebView2NavigationCompletedEventArgs_get_IsSuccess(args, &ok);
    LPWSTR uri = NULL;
    if (sender && SUCCEEDED(ICoreWebView2_get_Source(sender, &uri)) && uri) {
        artery_wv2_push_wide_event(ARTERY_WV2_EVT_LOAD_FINISHED, ok ? 1u : 0u, uri);
        CoTaskMemFree(uri);
    } else {
        artery_wv2_push_event(ARTERY_WV2_EVT_LOAD_FINISHED, ok ? 1u : 0u, NULL, 0u);
    }
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE src_chg_invoke(
    ICoreWebView2SourceChangedEventHandler *This,
    ICoreWebView2 *sender, ICoreWebView2SourceChangedEventArgs *args) {
    (void)args;
    if (is_stale(((SrcChgH *)This)->gen) || !sender) return S_OK;
    LPWSTR uri = NULL;
    if (SUCCEEDED(ICoreWebView2_get_Source(sender, &uri)) && uri) {
        artery_wv2_push_wide_event(ARTERY_WV2_EVT_URL_CHANGED, 0u, uri);
        CoTaskMemFree(uri);
    }
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE title_chg_invoke(
    ICoreWebView2DocumentTitleChangedEventHandler *This,
    ICoreWebView2 *sender, IUnknown *args) {
    (void)args;
    if (is_stale(((TitleChgH *)This)->gen) || !sender) return S_OK;
    LPWSTR title = NULL;
    if (SUCCEEDED(ICoreWebView2_get_DocumentTitle(sender, &title)) && title) {
        artery_wv2_push_wide_event(ARTERY_WV2_EVT_TITLE_CHANGED, 0u, title);
        CoTaskMemFree(title);
    }
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE hist_chg_invoke(
    ICoreWebView2HistoryChangedEventHandler *This,
    ICoreWebView2 *sender, IUnknown *args) {
    (void)args;
    if (is_stale(((HistChgH *)This)->gen) || !sender) return S_OK;
    BOOL can_back = FALSE, can_fwd = FALSE;
    (void)ICoreWebView2_get_CanGoBack(sender, &can_back);
    (void)ICoreWebView2_get_CanGoForward(sender, &can_fwd);
    uint32_t flag = (can_back ? 1u : 0u) | (can_fwd ? 2u : 0u);
    artery_wv2_push_event(ARTERY_WV2_EVT_HISTORY_CHANGED, flag, NULL, 0u);
    return S_OK;
}

static void register_handlers(ICoreWebView2 *webview, uint32_t gen) {
    g_nav_start_h.gen = gen;
    g_nav_done_h.gen = gen;
    g_src_chg_h.gen = gen;
    g_title_chg_h.gen = gen;
    g_hist_chg_h.gen = gen;
    if (SUCCEEDED(ICoreWebView2_add_NavigationStarting(
            webview, &g_nav_start_h.iface, &g_wv2.tok_nav_starting)))
        g_wv2.has_tok_nav_starting = 1u;
    if (SUCCEEDED(ICoreWebView2_add_NavigationCompleted(
            webview, &g_nav_done_h.iface, &g_wv2.tok_nav_completed)))
        g_wv2.has_tok_nav_completed = 1u;
    if (SUCCEEDED(ICoreWebView2_add_SourceChanged(
            webview, &g_src_chg_h.iface, &g_wv2.tok_source_changed)))
        g_wv2.has_tok_source_changed = 1u;
    if (SUCCEEDED(ICoreWebView2_add_DocumentTitleChanged(
            webview, &g_title_chg_h.iface, &g_wv2.tok_title_changed)))
        g_wv2.has_tok_title_changed = 1u;
    if (SUCCEEDED(ICoreWebView2_add_HistoryChanged(
            webview, &g_hist_chg_h.iface, &g_wv2.tok_history_changed)))
        g_wv2.has_tok_history_changed = 1u;
}

void artery_wv2_com_remove_handlers(ICoreWebView2 *webview) {
    if (!webview) return;
    if (g_wv2.has_tok_nav_starting) {
        (void)ICoreWebView2_remove_NavigationStarting(webview, g_wv2.tok_nav_starting);
        g_wv2.has_tok_nav_starting = 0u;
    }
    if (g_wv2.has_tok_nav_completed) {
        (void)ICoreWebView2_remove_NavigationCompleted(webview, g_wv2.tok_nav_completed);
        g_wv2.has_tok_nav_completed = 0u;
    }
    if (g_wv2.has_tok_source_changed) {
        (void)ICoreWebView2_remove_SourceChanged(webview, g_wv2.tok_source_changed);
        g_wv2.has_tok_source_changed = 0u;
    }
    if (g_wv2.has_tok_title_changed) {
        (void)ICoreWebView2_remove_DocumentTitleChanged(webview, g_wv2.tok_title_changed);
        g_wv2.has_tok_title_changed = 0u;
    }
    if (g_wv2.has_tok_history_changed) {
        (void)ICoreWebView2_remove_HistoryChanged(webview, g_wv2.tok_history_changed);
        g_wv2.has_tok_history_changed = 0u;
    }
}

static HRESULT STDMETHODCALLTYPE ctrl_invoke(
    ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *This,
    HRESULT error_code, ICoreWebView2Controller *result) {
    CtrlH *h = (CtrlH *)This;
    if (is_stale(h->gen)) return S_OK;
    g_wv2.init_pending = 0u;
    if (FAILED(error_code) || !result) {
        artery_wv2_push_init_failed(FAILED(error_code) ? error_code : E_POINTER, "ctrl_completed");
        return S_OK;
    }
    (void)ICoreWebView2Controller_AddRef(result);
    g_wv2.controller = result;
    ICoreWebView2 *webview = NULL;
    HRESULT hr = ICoreWebView2Controller_get_CoreWebView2(result, &webview);
    if (FAILED(hr) || !webview) {
        artery_wv2_push_init_failed(FAILED(hr) ? hr : E_FAIL, "get_core_webview2");
        return S_OK;
    }
    g_wv2.webview = webview;
    g_wv2.last_hr = S_OK;
    register_handlers(webview, h->gen);
    artery_wv2_apply_bounds_and_visibility();
    artery_wv2_flush_pending_url();
    artery_wv2_push_event(ARTERY_WV2_EVT_READY, 0u, NULL, 0u);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE env_invoke(
    ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *This,
    HRESULT error_code, ICoreWebView2Environment *result) {
    EnvH *h = (EnvH *)This;
    if (is_stale(h->gen) || !g_wv2.child_hwnd) return S_OK;
    if (FAILED(error_code) || !result) {
        g_wv2.init_pending = 0u;
        artery_wv2_push_init_failed(FAILED(error_code) ? error_code : E_POINTER, "env_completed");
        return S_OK;
    }
    (void)ICoreWebView2Environment_AddRef(result);
    g_wv2.env = result;
    g_ctrl_h.gen = h->gen;
    HRESULT hr = ICoreWebView2Environment_CreateCoreWebView2Controller(
        result, g_wv2.child_hwnd, &g_ctrl_h.iface);
    if (FAILED(hr)) {
        g_wv2.init_pending = 0u;
        artery_wv2_push_init_failed(hr, "create_ctrl");
    }
    return S_OK;
}

static ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandlerVtbl k_env_vtbl = {
    env_qi, env_addref, env_release, env_invoke
};
static ICoreWebView2CreateCoreWebView2ControllerCompletedHandlerVtbl k_ctrl_vtbl = {
    ctrl_qi, ctrl_addref, ctrl_release, ctrl_invoke
};
static ICoreWebView2NavigationStartingEventHandlerVtbl k_nav_start_vtbl = {
    nav_start_qi, nav_start_addref, nav_start_release, nav_start_invoke
};
static ICoreWebView2NavigationCompletedEventHandlerVtbl k_nav_done_vtbl = {
    nav_done_qi, nav_done_addref, nav_done_release, nav_done_invoke
};
static ICoreWebView2SourceChangedEventHandlerVtbl k_src_chg_vtbl = {
    src_chg_qi, src_chg_addref, src_chg_release, src_chg_invoke
};
static ICoreWebView2DocumentTitleChangedEventHandlerVtbl k_title_chg_vtbl = {
    title_chg_qi, title_chg_addref, title_chg_release, title_chg_invoke
};
static ICoreWebView2HistoryChangedEventHandlerVtbl k_hist_chg_vtbl = {
    hist_chg_qi, hist_chg_addref, hist_chg_release, hist_chg_invoke
};

HRESULT artery_wv2_com_start_env(PCWSTR user_data_folder, uint32_t gen) {
    g_env_h.iface.lpVtbl = &k_env_vtbl;
    g_ctrl_h.iface.lpVtbl = &k_ctrl_vtbl;
    g_nav_start_h.iface.lpVtbl = &k_nav_start_vtbl;
    g_nav_done_h.iface.lpVtbl = &k_nav_done_vtbl;
    g_src_chg_h.iface.lpVtbl = &k_src_chg_vtbl;
    g_title_chg_h.iface.lpVtbl = &k_title_chg_vtbl;
    g_hist_chg_h.iface.lpVtbl = &k_hist_chg_vtbl;
    g_env_h.gen = gen;
    return g_wv2.create_env_fn(NULL, user_data_folder, NULL, &g_env_h.iface);
}
