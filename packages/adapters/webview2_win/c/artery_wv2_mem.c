#include "artery_wv2.h"
#include <wchar.h>

static const GUID k_iid_unknown = {0x00000000,0x0000,0x0000,{0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}};
static const GUID k_iid_wv2_3 = {0xa0d6df20,0x3b92,0x416d,{0xaa,0x0c,0x43,0x7a,0x9c,0x72,0x78,0x57}};
static const GUID k_iid_wv2_19 = {0x6921f954,0x79b0,0x437f,{0xa9,0x97,0xc8,0x58,0x11,0x89,0x7c,0x68}};
static const GUID k_iid_try_suspend = {0x00f206a7,0x9d17,0x4605,{0x91,0xf6,0x4e,0x8e,0x4d,0xe1,0x92,0xe3}};
static const GUID k_iid_web_res_req = {0xab00b74c,0x15f1,0x4646,{0x80,0xe8,0xe7,0x63,0x41,0xd2,0x5d,0x71}};

static const WCHAR *const k_tracker_domains[18] = {
    L"doubleclick.net",
    L"googlesyndication.com",
    L"google-analytics.com",
    L"googletagmanager.com",
    L"adservice.google.com",
    L"connect.facebook.net",
    L"scorecardresearch.com",
    L"taboola.com",
    L"outbrain.com",
    L"criteo.com",
    L"hotjar.com",
    L"clarity.ms",
    L"segment.io",
    L"mixpanel.com",
    L"sentry.io",
    L"adsrvr.org",
    L"pubmatic.com",
    L"rubiconproject.com",
};

typedef struct MemTabCtx { uint32_t slot; uint32_t tab_gen; uint32_t env_gen; } MemTabCtx;
typedef struct WrrH { ICoreWebView2WebResourceRequestedEventHandler iface; MemTabCtx ctx; } WrrH;

static HRESULT mem_qi(void *self, REFIID riid, const GUID *expected, void **ppv) {
    if (!ppv) return E_POINTER;
    *ppv = NULL;
    if (!riid) return E_INVALIDARG;
    if (IsEqualGUID(riid, &k_iid_unknown) || IsEqualGUID(riid, expected)) {
        *ppv = self;
        return S_OK;
    }
    return E_NOINTERFACE;
}

static uint32_t mem_is_tab_stale(MemTabCtx ctx) {
    if (g_wv2.shutting_down != 0u || ctx.env_gen != g_wv2.generation) return 1u;
    if (ctx.slot >= ARTERY_WV2_MAX_TABS) return 1u;
    const ArteryWv2Tab *tab = &g_wv2.tabs[ctx.slot];
    return (!tab->used || tab->gen != ctx.tab_gen) ? 1u : 0u;
}

static WCHAR w_ascii_lower(WCHAR c) {
    return (c >= L'A' && c <= L'Z') ? (WCHAR)(c + 32) : c;
}

static uint32_t is_tracker_url_wide(PCWSTR url) {
    if (!url || url[0] == L'\0') return 0u;
    size_t len = wcslen(url);
    size_t start = 0u;
    if (len >= 3u) {
        for (size_t i = 0u; i + 2u < len; i++) {
            WCHAR c = url[i];
            if (c == L'/' || c == L'?' || c == L'#') break;
            if (c == L':' && url[i + 1u] == L'/' && url[i + 2u] == L'/') {
                start = i + 3u;
                break;
            }
        }
    }
    size_t end = len;
    for (size_t i = start; i < len; i++) {
        WCHAR c = url[i];
        if (c == L'/' || c == L'?' || c == L'#') {
            end = i;
            break;
        }
    }
    for (size_t i = start; i < end; i++) {
        if (url[i] == L'@') start = i + 1u;
    }
    if (start < end && url[start] == L'[') {
        for (size_t i = start + 1u; i < end; i++) {
            if (url[i] == L']') { end = i + 1u; break; }
        }
    } else {
        for (size_t i = start; i < end; i++) {
            if (url[i] == L':') { end = i; break; }
        }
    }
    while (end > start && url[end - 1u] == L'.') end--;
    if (start >= end) return 0u;
    size_t hlen = end - start;
    for (size_t d = 0u; d < 18u; d++) {
        const WCHAR *dom = k_tracker_domains[d];
        size_t dlen = wcslen(dom);
        if (hlen < dlen) continue;
        size_t off = hlen - dlen;
        if (off > 0u && url[start + off - 1u] != L'.') continue;
        uint32_t match = 1u;
        for (size_t i = 0u; i < dlen; i++) {
            if (w_ascii_lower(url[start + off + i]) != dom[i]) {
                match = 0u;
                break;
            }
        }
        if (match) return 1u;
    }
    return 0u;
}

static HRESULT STDMETHODCALLTYPE susp_qi(
    ICoreWebView2TrySuspendCompletedHandler *This, REFIID r, void **p) {
    return mem_qi(This, r, &k_iid_try_suspend, p);
}
static ULONG STDMETHODCALLTYPE susp_addref(ICoreWebView2TrySuspendCompletedHandler *This) {
    (void)This; return 1u;
}
static ULONG STDMETHODCALLTYPE susp_release(ICoreWebView2TrySuspendCompletedHandler *This) {
    (void)This; return 1u;
}
static HRESULT STDMETHODCALLTYPE susp_invoke(
    ICoreWebView2TrySuspendCompletedHandler *This, HRESULT err, BOOL result) {
    (void)This; (void)err; (void)result; return S_OK;
}

static ICoreWebView2TrySuspendCompletedHandlerVtbl k_susp_vtbl = {
    susp_qi, susp_addref, susp_release, susp_invoke
};
static ICoreWebView2TrySuspendCompletedHandler g_susp_h = { .lpVtbl = &k_susp_vtbl };

static HRESULT STDMETHODCALLTYPE wrr_qi(
    ICoreWebView2WebResourceRequestedEventHandler *This, REFIID r, void **p) {
    return mem_qi(This, r, &k_iid_web_res_req, p);
}
static ULONG STDMETHODCALLTYPE wrr_addref(ICoreWebView2WebResourceRequestedEventHandler *This) {
    (void)This; return 1u;
}
static ULONG STDMETHODCALLTYPE wrr_release(ICoreWebView2WebResourceRequestedEventHandler *This) {
    (void)This; return 1u;
}
static HRESULT STDMETHODCALLTYPE wrr_invoke(
    ICoreWebView2WebResourceRequestedEventHandler *This,
    ICoreWebView2 *sender, ICoreWebView2WebResourceRequestedEventArgs *args) {
    (void)sender;
    if (g_wv2.tracker_blocking == 0u || !g_wv2.env || !args) return S_OK;
    if (mem_is_tab_stale(((WrrH *)This)->ctx)) return S_OK;
    ICoreWebView2WebResourceRequest *req = NULL;
    if (FAILED(ICoreWebView2WebResourceRequestedEventArgs_get_Request(args, &req)) || !req) {
        return S_OK;
    }
    LPWSTR uri = NULL;
    HRESULT hr = ICoreWebView2WebResourceRequest_get_Uri(req, &uri);
    (void)ICoreWebView2WebResourceRequest_Release(req);
    if (SUCCEEDED(hr) && uri) {
        if (is_tracker_url_wide(uri)) {
            ICoreWebView2WebResourceResponse *resp = NULL;
            HRESULT rhr = ICoreWebView2Environment_CreateWebResourceResponse(
                g_wv2.env, NULL, 204, L"No Content", L"", &resp);
            if (SUCCEEDED(rhr) && resp) {
                (void)ICoreWebView2WebResourceRequestedEventArgs_put_Response(args, resp);
                (void)ICoreWebView2WebResourceResponse_Release(resp);
                (void)InterlockedIncrement64(&g_wv2.blocked_count);
            }
        }
        CoTaskMemFree(uri);
    }
    return S_OK;
}

static ICoreWebView2WebResourceRequestedEventHandlerVtbl k_wrr_vtbl = {
    wrr_qi, wrr_addref, wrr_release, wrr_invoke
};
static WrrH g_wrr_h[ARTERY_WV2_MAX_TABS];

void artery_wv2_apply_memory_target(ICoreWebView2 *wv, uint32_t low) {
    if (!wv) return;
    ICoreWebView2_19 *wv19 = NULL;
    if (SUCCEEDED(ICoreWebView2_QueryInterface(wv, &k_iid_wv2_19, (void **)&wv19)) && wv19) {
        COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL level = low
            ? COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL_LOW
            : COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL_NORMAL;
        (void)ICoreWebView2_19_put_MemoryUsageTargetLevel(wv19, level);
        (void)ICoreWebView2_19_Release(wv19);
    }
}

void artery_wv2_suspend_tab(uint64_t tab_id) {
    for (uint32_t i = 0u; i < ARTERY_WV2_MAX_TABS; i++) {
        ArteryWv2Tab *t = &g_wv2.tabs[i];
        if (!t->used || t->tab_id != tab_id) continue;
        if (t->controller) (void)ICoreWebView2Controller_put_IsVisible(t->controller, FALSE);
        if (t->child_hwnd) (void)ShowWindow(t->child_hwnd, SW_HIDE);
        if (t->webview) {
            artery_wv2_apply_memory_target(t->webview, 1u);
            ICoreWebView2_3 *wv3 = NULL;
            if (SUCCEEDED(ICoreWebView2_QueryInterface(t->webview, &k_iid_wv2_3, (void **)&wv3)) && wv3) {
                (void)ICoreWebView2_3_TrySuspend(wv3, &g_susp_h);
                (void)ICoreWebView2_3_Release(wv3);
            }
        }
        return;
    }
}

void artery_wv2_resume_tab(uint64_t tab_id) {
    for (uint32_t i = 0u; i < ARTERY_WV2_MAX_TABS; i++) {
        ArteryWv2Tab *t = &g_wv2.tabs[i];
        if (!t->used || t->tab_id != tab_id) continue;
        if (t->webview) {
            ICoreWebView2_3 *wv3 = NULL;
            if (SUCCEEDED(ICoreWebView2_QueryInterface(t->webview, &k_iid_wv2_3, (void **)&wv3)) && wv3) {
                (void)ICoreWebView2_3_Resume(wv3);
                (void)ICoreWebView2_3_Release(wv3);
            }
            artery_wv2_apply_memory_target(t->webview, 0u);
        }
        return;
    }
}

void artery_wv2_attach_tracker_filter(
    ArteryWv2Tab *tab, uint32_t slot, uint32_t tab_gen, uint32_t env_gen) {
    if (!tab || !tab->webview || slot >= ARTERY_WV2_MAX_TABS) return;
    g_wrr_h[slot].iface.lpVtbl = &k_wrr_vtbl;
    g_wrr_h[slot].ctx = (MemTabCtx){ .slot = slot, .tab_gen = tab_gen, .env_gen = env_gen };
    (void)ICoreWebView2_AddWebResourceRequestedFilter(
        tab->webview, L"*", COREWEBVIEW2_WEB_RESOURCE_CONTEXT_ALL);
    if (SUCCEEDED(ICoreWebView2_add_WebResourceRequested(
            tab->webview, &g_wrr_h[slot].iface, &tab->tok_web_res_req))) {
        tab->has_tok_web_res_req = 1u;
    }
}

void artery_wv2_detach_tracker_filter(ArteryWv2Tab *tab) {
    if (!tab || !tab->webview || !tab->has_tok_web_res_req) return;
    (void)ICoreWebView2_remove_WebResourceRequested(tab->webview, tab->tok_web_res_req);
    tab->has_tok_web_res_req = 0u;
}

void artery_wv2_set_tracker_blocking(uint32_t enabled) {
    g_wv2.tracker_blocking = enabled ? 1u : 0u;
}

uint64_t artery_wv2_blocked_count(void) {
    return (uint64_t)InterlockedCompareExchange64(&g_wv2.blocked_count, 0, 0);
}
