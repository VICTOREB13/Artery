#include "artery_wv2.h"
#include <string.h>
#include <wchar.h>

static const GUID k_iid_unknown = {0x00000000,0x0000,0x0000,{0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}};
static const GUID k_iid_env_opts = {0x2fde08a8,0x1e9a,0x4766,{0x8c,0x05,0x95,0xa9,0xce,0xb9,0xd1,0xc5}};

static const WCHAR k_args_eco[] =
    L"--disable-background-networking "
    L"--disable-component-update "
    L"--disable-default-apps "
    L"--disable-sync "
    L"--metrics-recording-only "
    L"--no-first-run "
    L"--disable-breakpad "
    L"--disable-crash-reporter "
    L"--disable-domain-reliability "
    L"--disable-features=msEdgeSidebarV2,msSmartScreenProtection,Translate,"
    L"OptimizationHints,MediaRouter,DialMediaRouteProvider,"
    L"InterestFeedContentSuggestions,msEdgeAccountConsistency,msImplicitSignIn "
    L"--disk-cache-size=33554432 "
    L"--media-cache-size=16777216 "
    L"--js-flags=--optimize-for-size "
    L"--renderer-process-limit=2";

static const WCHAR k_args_balanced[] =
    L"--disable-background-networking "
    L"--disable-component-update "
    L"--disable-default-apps "
    L"--disable-sync "
    L"--metrics-recording-only "
    L"--no-first-run "
    L"--disable-breakpad "
    L"--disable-crash-reporter "
    L"--disable-domain-reliability "
    L"--disable-features=msEdgeSidebarV2,msSmartScreenProtection,Translate,"
    L"OptimizationHints,MediaRouter,DialMediaRouteProvider,"
    L"InterestFeedContentSuggestions,msEdgeAccountConsistency,msImplicitSignIn "
    L"--disk-cache-size=33554432 "
    L"--media-cache-size=16777216 "
    L"--renderer-process-limit=4";

static LPWSTR dup_cotask_wide(const WCHAR *src) {
    size_t bytes = (wcslen(src) + 1u) * sizeof(WCHAR);
    LPWSTR out = (LPWSTR)CoTaskMemAlloc(bytes);
    if (out) {
        memcpy(out, src, bytes);
    }
    return out;
}

static HRESULT STDMETHODCALLTYPE envopts_qi(
    ICoreWebView2EnvironmentOptions *This, REFIID riid, void **ppv) {
    if (!ppv) return E_POINTER;
    *ppv = NULL;
    if (!riid) return E_INVALIDARG;
    if (IsEqualGUID(riid, &k_iid_unknown) || IsEqualGUID(riid, &k_iid_env_opts)) {
        *ppv = This;
        return S_OK;
    }
    return E_NOINTERFACE;
}

static ULONG STDMETHODCALLTYPE envopts_addref(ICoreWebView2EnvironmentOptions *This) {
    (void)This;
    return 1u;
}

static ULONG STDMETHODCALLTYPE envopts_release(ICoreWebView2EnvironmentOptions *This) {
    (void)This;
    return 1u;
}

static HRESULT STDMETHODCALLTYPE envopts_get_args(
    ICoreWebView2EnvironmentOptions *This, LPWSTR *value) {
    (void)This;
    if (!value) return E_POINTER;
    const WCHAR *src = (g_wv2.eco_profile != 0u) ? k_args_eco : k_args_balanced;
    *value = dup_cotask_wide(src);
    return *value ? S_OK : E_OUTOFMEMORY;
}

static HRESULT STDMETHODCALLTYPE envopts_put_args(
    ICoreWebView2EnvironmentOptions *This, LPCWSTR value) {
    (void)This;
    (void)value;
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE envopts_get_lang(
    ICoreWebView2EnvironmentOptions *This, LPWSTR *value) {
    (void)This;
    if (!value) return E_POINTER;
    *value = NULL;
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE envopts_put_lang(
    ICoreWebView2EnvironmentOptions *This, LPCWSTR value) {
    (void)This;
    (void)value;
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE envopts_get_ver(
    ICoreWebView2EnvironmentOptions *This, LPWSTR *value) {
    (void)This;
    if (!value) return E_POINTER;
    *value = dup_cotask_wide(L"160.0.4443.33");
    return *value ? S_OK : E_OUTOFMEMORY;
}

static HRESULT STDMETHODCALLTYPE envopts_put_ver(
    ICoreWebView2EnvironmentOptions *This, LPCWSTR value) {
    (void)This;
    (void)value;
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE envopts_get_sso(
    ICoreWebView2EnvironmentOptions *This, BOOL *allow) {
    (void)This;
    if (!allow) return E_POINTER;
    *allow = FALSE;
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE envopts_put_sso(
    ICoreWebView2EnvironmentOptions *This, BOOL allow) {
    (void)This;
    (void)allow;
    return S_OK;
}

static ICoreWebView2EnvironmentOptionsVtbl k_envopts_vtbl = {
    envopts_qi,
    envopts_addref,
    envopts_release,
    envopts_get_args,
    envopts_put_args,
    envopts_get_lang,
    envopts_put_lang,
    envopts_get_ver,
    envopts_put_ver,
    envopts_get_sso,
    envopts_put_sso,
};

static ICoreWebView2EnvironmentOptions g_envopts = { .lpVtbl = &k_envopts_vtbl };

ICoreWebView2EnvironmentOptions *artery_wv2_env_options(void) {
    return &g_envopts;
}

static uint32_t dir_has_runtime_exe(const WCHAR *dir) {
    if (!dir || dir[0] == L'\0') return 0u;
    size_t dlen = wcslen(dir);
    const WCHAR *exe = L"\\msedgewebview2.exe";
    size_t elen = wcslen(exe);
    if (dlen + elen + 1u > 1024u) return 0u;
    WCHAR probe[1024];
    memcpy(probe, dir, dlen * sizeof(WCHAR));
    size_t pos = dlen;
    if (pos > 0u && (probe[pos - 1u] == L'\\' || probe[pos - 1u] == L'/')) {
        pos--;
    }
    memcpy(&probe[pos], exe, (elen + 1u) * sizeof(WCHAR));
    DWORD attrs = GetFileAttributesW(probe);
    return (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0u) ? 1u : 0u;
}

static uint32_t copy_dir_out(const WCHAR *src, WCHAR *out_dir, size_t cap) {
    if (!out_dir || cap == 0u) return 0u;
    size_t len = wcslen(src);
    if (len + 1u > cap) return 0u;
    memcpy(out_dir, src, (len + 1u) * sizeof(WCHAR));
    return 1u;
}

uint32_t artery_wv2_detect_runtime_dir(WCHAR *out_dir, size_t cap) {
    WCHAR candidate[1024];
    DWORD n = GetEnvironmentVariableW(L"ARTERY_RUNTIME_DIR", candidate, 1024u);
    if (n > 0u && n < 1024u && dir_has_runtime_exe(candidate) && copy_dir_out(candidate, out_dir, cap)) {
        g_wv2.runtime_is_standalone = 1u;
        return 1u;
    }
    DWORD len = GetModuleFileNameW(NULL, candidate, 1024u);
    if (len > 0u && len < 1024u) {
        WCHAR *sep = NULL;
        for (DWORD i = len; i > 0u; i--) {
            if (candidate[i - 1u] == L'\\' || candidate[i - 1u] == L'/') {
                sep = &candidate[i];
                break;
            }
        }
        const WCHAR *rt = L"runtime";
        size_t rt_len = wcslen(rt);
        if (sep && (size_t)(sep - candidate) + rt_len + 1u <= 1024u) {
            memcpy(sep, rt, (rt_len + 1u) * sizeof(WCHAR));
            if (dir_has_runtime_exe(candidate) && copy_dir_out(candidate, out_dir, cap)) {
                g_wv2.runtime_is_standalone = 1u;
                return 1u;
            }
        }
    }
    static const WCHAR k_dist_rt[] = L"dist\\runtime";
    if (dir_has_runtime_exe(k_dist_rt) && copy_dir_out(k_dist_rt, out_dir, cap)) {
        g_wv2.runtime_is_standalone = 1u;
        return 1u;
    }
    g_wv2.runtime_is_standalone = 0u;
    return 0u;
}

void artery_wv2_set_eco_profile(uint32_t eco) {
    g_wv2.eco_profile = eco ? 1u : 0u;
}

void artery_wv2_detach_console(void) {
    (void)FreeConsole();
}

void artery_wv2_trim_memory(void) {
    (void)SetProcessWorkingSetSizeEx(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1, 0u);
}

uint32_t artery_wv2_runtime_mode(void) {
    return g_wv2.runtime_is_standalone ? 1u : 0u;
}
