#include "artery_wv2.h"
#include <limits.h>
#include <string.h>
#include <wchar.h>

static uint64_t utf8_clamp_boundary(const uint8_t *buf, uint64_t full_len, uint64_t cap) {
    if (full_len <= cap) {
        return full_len;
    }
    uint64_t n = cap;
    while (n > 0u && (buf[n] & 0xC0u) == 0x80u) {
        n--;
    }
    return n;
}

WCHAR *artery_wv2_utf8_to_wide(const uint8_t *utf8, uint64_t len) {
    HANDLE heap = GetProcessHeap();
    if (!utf8 || len == 0u) {
        return (WCHAR *)HeapAlloc(heap, HEAP_ZERO_MEMORY, sizeof(WCHAR));
    }
    if (len > (uint64_t)INT_MAX) {
        return NULL;
    }
    int needed = MultiByteToWideChar(CP_UTF8, 0, (const char *)utf8, (int)len, NULL, 0);
    if (needed <= 0) {
        return NULL;
    }
    WCHAR *buf = (WCHAR *)HeapAlloc(heap, 0, ((size_t)needed + 1u) * sizeof(WCHAR));
    if (!buf) {
        return NULL;
    }
    int written = MultiByteToWideChar(CP_UTF8, 0, (const char *)utf8, (int)len, buf, needed);
    if (written <= 0) {
        HeapFree(heap, 0, buf);
        return NULL;
    }
    buf[written] = L'\0';
    return buf;
}

void artery_wv2_free_wide(WCHAR *wstr) {
    if (wstr) {
        HeapFree(GetProcessHeap(), 0, wstr);
    }
}

void artery_wv2_push_event(uint32_t kind, uint32_t flag, const uint8_t *text, uint64_t text_len) {
    AcquireSRWLockExclusive(&g_wv2.evt_lock);
    if (g_wv2.evt_count == ARTERY_WV2_QUEUE_CAP) {
        g_wv2.evt_head = (g_wv2.evt_head + 1u) & (ARTERY_WV2_QUEUE_CAP - 1u);
        g_wv2.evt_count--;
    }
    ArteryWv2EventSlot *slot = &g_wv2.evt_ring[g_wv2.evt_tail];
    slot->kind = kind;
    slot->flag = flag;
    if (text && text_len > 0u) {
        uint64_t n = utf8_clamp_boundary(text, text_len, ARTERY_WV2_TEXT_MAX);
        memcpy(slot->text, text, (size_t)n);
        slot->text_len = (uint32_t)n;
    } else {
        slot->text_len = 0u;
    }
    g_wv2.evt_tail = (g_wv2.evt_tail + 1u) & (ARTERY_WV2_QUEUE_CAP - 1u);
    g_wv2.evt_count++;
    ReleaseSRWLockExclusive(&g_wv2.evt_lock);
}

void artery_wv2_push_wide_event(uint32_t kind, uint32_t flag, PCWSTR wtext) {
    if (!wtext || wtext[0] == L'\0') {
        artery_wv2_push_event(kind, flag, NULL, 0u);
        return;
    }
    int needed = WideCharToMultiByte(CP_UTF8, 0, wtext, -1, NULL, 0, NULL, NULL);
    if (needed <= 1) {
        artery_wv2_push_event(kind, flag, NULL, 0u);
        return;
    }
    uint8_t stack_buf[ARTERY_WV2_TEXT_MAX];
    uint8_t *buf = stack_buf;
    BOOL heap_used = FALSE;
    if ((size_t)needed > sizeof(stack_buf)) {
        buf = (uint8_t *)HeapAlloc(GetProcessHeap(), 0, (size_t)needed);
        if (!buf) {
            artery_wv2_push_event(kind, flag, NULL, 0u);
            return;
        }
        heap_used = TRUE;
    }
    int written = WideCharToMultiByte(CP_UTF8, 0, wtext, -1, (char *)buf, needed, NULL, NULL);
    if (written > 1) {
        artery_wv2_push_event(kind, flag, buf, (uint64_t)(written - 1));
    } else {
        artery_wv2_push_event(kind, flag, NULL, 0u);
    }
    if (heap_used) {
        HeapFree(GetProcessHeap(), 0, buf);
    }
}

void artery_wv2_push_init_failed(HRESULT hr, const char *stage) {
    g_wv2.last_hr = hr;
    uint64_t slen = stage ? (uint64_t)strlen(stage) : 0u;
    artery_wv2_push_event(ARTERY_WV2_EVT_INIT_FAILED, (uint32_t)hr, (const uint8_t *)stage, slen);
}

uint32_t artery_wv2_poll_event(uint32_t *kind_out,
                               uint32_t *flag_out,
                               uint8_t *text_buf,
                               uint64_t text_cap,
                               uint64_t *text_len_out) {
    AcquireSRWLockExclusive(&g_wv2.evt_lock);
    if (g_wv2.evt_count == 0u) {
        ReleaseSRWLockExclusive(&g_wv2.evt_lock);
        return 0u;
    }
    ArteryWv2EventSlot *slot = &g_wv2.evt_ring[g_wv2.evt_head];
    if (kind_out) {
        *kind_out = slot->kind;
    }
    if (flag_out) {
        *flag_out = slot->flag;
    }
    uint64_t copy_len = 0u;
    if (slot->text_len > 0u && text_buf && text_cap > 0u) {
        copy_len = utf8_clamp_boundary(slot->text, (uint64_t)slot->text_len, text_cap);
        memcpy(text_buf, slot->text, (size_t)copy_len);
    }
    if (text_len_out) {
        *text_len_out = copy_len;
    }
    g_wv2.evt_head = (g_wv2.evt_head + 1u) & (ARTERY_WV2_QUEUE_CAP - 1u);
    g_wv2.evt_count--;
    ReleaseSRWLockExclusive(&g_wv2.evt_lock);
    return 1u;
}

typedef struct HostFindCtx {
    DWORD        pid;
    const WCHAR *target;
    HWND         exact_visible;
    HWND         exact_any;
    HWND         first_visible_titled;
} HostFindCtx;

static BOOL CALLBACK enum_host_cb(HWND hwnd, LPARAM lparam) {
    HostFindCtx *ctx = (HostFindCtx *)lparam;
    DWORD pid = 0u;
    (void)GetWindowThreadProcessId(hwnd, &pid);
    if (pid != ctx->pid) {
        return TRUE;
    }
    WCHAR cls[64];
    if (GetClassNameW(hwnd, cls, 64) > 0 && wcscmp(cls, ARTERY_WV2_CLASS_NAME) == 0) {
        return TRUE;
    }
    WCHAR title[512];
    int tlen = GetWindowTextW(hwnd, title, 512);
    BOOL visible = IsWindowVisible(hwnd);
    if (tlen > 0 && visible && !ctx->first_visible_titled) {
        ctx->first_visible_titled = hwnd;
    }
    if (ctx->target && ctx->target[0] != L'\0' && tlen > 0 && wcscmp(title, ctx->target) == 0) {
        if (visible) {
            ctx->exact_visible = hwnd;
            return FALSE;
        }
        if (!ctx->exact_any) {
            ctx->exact_any = hwnd;
        }
    }
    return TRUE;
}

uint64_t artery_wv2_find_host_hwnd(const uint8_t *title_utf8, uint64_t title_len) {
    WCHAR *target = (title_utf8 && title_len > 0u) ? artery_wv2_utf8_to_wide(title_utf8, title_len) : NULL;
    HostFindCtx ctx = { .pid = GetCurrentProcessId(), .target = target };
    (void)EnumWindows(enum_host_cb, (LPARAM)&ctx);
    artery_wv2_free_wide(target);
    HWND found = ctx.exact_visible ? ctx.exact_visible
               : ctx.exact_any ? ctx.exact_any
               : ctx.first_visible_titled;
    return (uint64_t)(uintptr_t)found;
}

static HMODULE try_load_dll(const WCHAR *path) {
    HMODULE mod = LoadLibraryW(path);
    if (!mod) {
        return NULL;
    }
    ArteryCreateEnvFn fn = (ArteryCreateEnvFn)(void *)GetProcAddress(
        mod, "CreateCoreWebView2EnvironmentWithOptions");
    if (!fn) {
        FreeLibrary(mod);
        return NULL;
    }
    g_wv2.loader_mod = mod;
    g_wv2.create_env_fn = fn;
    return mod;
}

HRESULT artery_wv2_ensure_loader(void) {
    if (g_wv2.loader_mod && g_wv2.create_env_fn) {
        return S_OK;
    }
    WCHAR exe_path[1024];
    DWORD len = GetModuleFileNameW(NULL, exe_path, 1024u);
    if (len > 0u && len < 1024u) {
        WCHAR *sep = NULL;
        for (DWORD i = len; i > 0u; i--) {
            if (exe_path[i - 1u] == L'\\' || exe_path[i - 1u] == L'/') {
                sep = &exe_path[i];
                break;
            }
        }
        const WCHAR *dll = L"WebView2Loader.dll";
        size_t dll_len = wcslen(dll);
        if (sep && (size_t)(sep - exe_path) + dll_len + 1u <= 1024u) {
            memcpy(sep, dll, (dll_len + 1u) * sizeof(WCHAR));
            if (try_load_dll(exe_path)) {
                return S_OK;
            }
        }
    }
    static const WCHAR *const k_candidates[] = {
        L"vendor\\x64\\WebView2Loader.dll",
        L"packages\\adapters\\webview2_win\\vendor\\x64\\WebView2Loader.dll",
        L"WebView2Loader.dll"
    };
    for (size_t i = 0u; i < sizeof(k_candidates) / sizeof(k_candidates[0]); i++) {
        if (try_load_dll(k_candidates[i])) {
            return S_OK;
        }
    }
    DWORD err = GetLastError();
    return err != 0u ? HRESULT_FROM_WIN32(err) : E_FAIL;
}
