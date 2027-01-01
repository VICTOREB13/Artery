#include "artery_cef.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

ArteryCefState g_cef = {
    .eco_profile = 1u,
    .tracker_blocking = 1,
    .tab_lock = SRWLOCK_INIT,
    .evt_lock = SRWLOCK_INIT
};

static uint64_t utf8_clamp_boundary(const uint8_t *buf, uint64_t full_len, uint64_t cap) {
    if (full_len <= cap) return full_len;
    uint64_t n = cap;
    while (n > 0u && (buf[n] & 0xC0u) == 0x80u) n--;
    return n;
}

static WCHAR *utf8_to_wide_alloc(const uint8_t *utf8, uint64_t len) {
    if (!utf8 || len == 0u || len > (uint64_t)INT_MAX) return NULL;
    int needed = MultiByteToWideChar(CP_UTF8, 0, (const char *)utf8, (int)len, NULL, 0);
    if (needed <= 0) return NULL;
    WCHAR *buf = (WCHAR *)HeapAlloc(GetProcessHeap(), 0, ((size_t)needed + 1u) * sizeof(WCHAR));
    if (!buf) return NULL;
    int written = MultiByteToWideChar(CP_UTF8, 0, (const char *)utf8, (int)len, buf, needed);
    if (written <= 0) { HeapFree(GetProcessHeap(), 0, buf); return NULL; }
    buf[written] = L'\0';
    return buf;
}

static cef_string_t cef_str_view_w(const WCHAR *wstr) {
    cef_string_t s = { 0 };
    if (wstr && wstr[0] != L'\0') {
        s.str = (char16_t *)wstr;
        s.length = wcslen(wstr);
    }
    return s;
}

static int file_exists_w(const WCHAR *dir, const WCHAR *name) {
    WCHAR full[MAX_PATH];
    size_t dlen = wcslen(dir), nlen = wcslen(name);
    if (dlen + 1u + nlen + 1u > MAX_PATH) return 0;
    memcpy(full, dir, dlen * sizeof(WCHAR));
    full[dlen] = L'\\';
    memcpy(full + dlen + 1u, name, (nlen + 1u) * sizeof(WCHAR));
    DWORD attr = GetFileAttributesW(full);
    return (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY)) ? 1 : 0;
}

static uint32_t try_cef_dir(const WCHAR *dir, WCHAR *out_dir, size_t cap) {
    if (!dir || dir[0] == L'\0') return 0u;
    WCHAR full[MAX_PATH];
    DWORD n = GetFullPathNameW(dir, MAX_PATH, full, NULL);
    if (n == 0u || n >= MAX_PATH) return 0u;
    while (n > 3u && (full[n - 1u] == L'\\' || full[n - 1u] == L'/')) full[--n] = L'\0';
    if (!file_exists_w(full, L"libcef.dll") || !file_exists_w(full, L"artery_cef_sub.exe")) {
        return 0u;
    }
    if (out_dir && cap > 0u) {
        if ((size_t)n + 1u > cap) return 0u;
        memcpy(out_dir, full, ((size_t)n + 1u) * sizeof(WCHAR));
    }
    return 1u;
}

uint32_t artery_cef_detect_dir(WCHAR *out_dir, size_t cap) {
    WCHAR env_buf[MAX_PATH];
    DWORD elen = GetEnvironmentVariableW(L"ARTERY_CEF_DIR", env_buf, MAX_PATH);
    if (elen > 0u && elen < MAX_PATH && try_cef_dir(env_buf, out_dir, cap)) return 1u;

    WCHAR exe_dir[MAX_PATH];
    DWORD len = GetModuleFileNameW(NULL, exe_dir, MAX_PATH);
    if (len > 0u && len < MAX_PATH) {
        WCHAR *sep = NULL;
        for (DWORD i = len; i > 0u; i--) {
            if (exe_dir[i - 1u] == L'\\' || exe_dir[i - 1u] == L'/') { sep = &exe_dir[i]; break; }
        }
        if (sep && (size_t)(sep - exe_dir) + 4u < MAX_PATH) {
            wcscpy(sep, L"cef");
            if (try_cef_dir(exe_dir, out_dir, cap)) return 1u;
        }
    }
    return try_cef_dir(L"dist\\cef", out_dir, cap);
}

uint32_t artery_cef_available(void) {
    WCHAR dir[MAX_PATH];
    return artery_cef_detect_dir(dir, MAX_PATH);
}

void artery_cef_push_event(uint32_t kind, uint32_t flag, const uint8_t *text, uint64_t text_len) {
    AcquireSRWLockExclusive(&g_cef.evt_lock);
    if (g_cef.evt_count == ARTERY_CEF_QUEUE_CAP) {
        g_cef.evt_head = (g_cef.evt_head + 1u) & (ARTERY_CEF_QUEUE_CAP - 1u);
        g_cef.evt_count--;
    }
    ArteryCefEventSlot *slot = &g_cef.evt_ring[g_cef.evt_tail];
    slot->kind = kind;
    slot->flag = flag;
    if (text && text_len > 0u) {
        uint64_t n = utf8_clamp_boundary(text, text_len, ARTERY_CEF_TEXT_MAX);
        memcpy(slot->text, text, (size_t)n);
        slot->text_len = (uint32_t)n;
    } else {
        slot->text_len = 0u;
    }
    g_cef.evt_tail = (g_cef.evt_tail + 1u) & (ARTERY_CEF_QUEUE_CAP - 1u);
    g_cef.evt_count++;
    ReleaseSRWLockExclusive(&g_cef.evt_lock);
}

void artery_cef_push_cef_str_event(uint32_t kind, uint32_t flag, const cef_string_t *str) {
    if (!str || !str->str || str->length == 0u || !g_cef.fn.utf16_to_utf8 || !g_cef.fn.utf8_clear) {
        artery_cef_push_event(kind, flag, NULL, 0u);
        return;
    }
    cef_string_utf8_t u8 = { 0 };
    if (g_cef.fn.utf16_to_utf8(str->str, str->length, &u8) && u8.str && u8.length > 0u) {
        artery_cef_push_event(kind, flag, (const uint8_t *)u8.str, (uint64_t)u8.length);
    } else {
        artery_cef_push_event(kind, flag, NULL, 0u);
    }
    g_cef.fn.utf8_clear(&u8);
}

void artery_cef_push_init_failed(int32_t code, const char *stage) {
    g_cef.last_error = code;
    uint64_t slen = stage ? (uint64_t)strlen(stage) : 0u;
    artery_cef_push_event(ARTERY_CEF_EVT_INIT_FAILED, (uint32_t)code, (const uint8_t *)stage, slen);
}

uint32_t artery_cef_poll_event(uint32_t *kind_out, uint32_t *flag_out,
                               uint8_t *text_buf, uint64_t text_cap, uint64_t *text_len_out) {
    AcquireSRWLockExclusive(&g_cef.evt_lock);
    if (g_cef.evt_count == 0u) { ReleaseSRWLockExclusive(&g_cef.evt_lock); return 0u; }
    ArteryCefEventSlot *slot = &g_cef.evt_ring[g_cef.evt_head];
    if (kind_out) *kind_out = slot->kind;
    if (flag_out) *flag_out = slot->flag;
    uint64_t copy_len = 0u;
    if (slot->text_len > 0u && text_buf && text_cap > 0u) {
        copy_len = utf8_clamp_boundary(slot->text, (uint64_t)slot->text_len, text_cap);
        memcpy(text_buf, slot->text, (size_t)copy_len);
    }
    if (text_len_out) *text_len_out = copy_len;
    g_cef.evt_head = (g_cef.evt_head + 1u) & (ARTERY_CEF_QUEUE_CAP - 1u);
    g_cef.evt_count--;
    ReleaseSRWLockExclusive(&g_cef.evt_lock);
    return 1u;
}

static int resolve_cef_fns(HMODULE mod, ArteryCefFns *fn) {
#define LOAD_SYM(field, sym) \
    fn->field = (__typeof__(fn->field))(void *)GetProcAddress(mod, sym); \
    if (!fn->field) return 0
    LOAD_SYM(api_hash, "cef_api_hash");
    LOAD_SYM(initialize, "cef_initialize");
    LOAD_SYM(shutdown, "cef_shutdown");
    LOAD_SYM(do_message_loop_work, "cef_do_message_loop_work");
    LOAD_SYM(post_task, "cef_post_task");
    LOAD_SYM(currently_on, "cef_currently_on");
    LOAD_SYM(create_browser, "cef_browser_host_create_browser");
    LOAD_SYM(utf8_to_utf16, "cef_string_utf8_to_utf16");
    LOAD_SYM(utf16_to_utf8, "cef_string_utf16_to_utf8");
    LOAD_SYM(utf16_clear, "cef_string_utf16_clear");
    LOAD_SYM(utf8_clear, "cef_string_utf8_clear");
    LOAD_SYM(userfree_utf16_free, "cef_string_userfree_utf16_free");
    LOAD_SYM(utf16_set, "cef_string_utf16_set");
#undef LOAD_SYM
    fn->str_list_size = (__typeof__(fn->str_list_size))(void *)GetProcAddress(mod, "cef_string_list_size");
    fn->str_list_value = (__typeof__(fn->str_list_value))(void *)GetProcAddress(mod, "cef_string_list_value");
    return 1;
}

static void join_path_w(WCHAR *dst, size_t cap, const WCHAR *dir, const WCHAR *leaf) {
    size_t dlen = wcslen(dir), llen = wcslen(leaf);
    if (dlen + 1u + llen + 1u > cap) { dst[0] = L'\0'; return; }
    memcpy(dst, dir, dlen * sizeof(WCHAR));
    dst[dlen] = L'\\';
    memcpy(dst + dlen + 1u, leaf, (llen + 1u) * sizeof(WCHAR));
}

int32_t artery_cef_init(uint64_t parent_hwnd_u64,
                        const uint8_t *user_data_utf8, uint64_t user_data_len) {
    HWND parent = (HWND)(uintptr_t)parent_hwnd_u64;
    if (!parent || !IsWindow(parent)) { artery_cef_push_init_failed(-1, "bad_parent"); return -1; }
    if (InterlockedCompareExchange(&g_cef.initialized, 0, 0) && g_cef.parent_hwnd == parent) return 0;
    if (InterlockedCompareExchange(&g_cef.initialized, 0, 0)) artery_cef_shutdown();

    WCHAR cef_dir[MAX_PATH], dll_path[MAX_PATH], sub_path[MAX_PATH], loc_path[MAX_PATH];
    if (!artery_cef_detect_dir(cef_dir, MAX_PATH)) {
        artery_cef_push_init_failed(-2, "cef_dir_missing");
        return -2;
    }
    join_path_w(dll_path, MAX_PATH, cef_dir, L"libcef.dll");
    join_path_w(sub_path, MAX_PATH, cef_dir, L"artery_cef_sub.exe");
    join_path_w(loc_path, MAX_PATH, cef_dir, L"locales");

    HMODULE mod = LoadLibraryExW(dll_path, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!mod) { artery_cef_push_init_failed(-3, "load_libcef"); return -3; }
    ArteryCefFns fn = { 0 };
    if (!resolve_cef_fns(mod, &fn)) {
        FreeLibrary(mod);
        artery_cef_push_init_failed(-4, "resolve_syms");
        return -4;
    }
    const char *hash = fn.api_hash(CEF_API_VERSION, 0);
    if (!hash || strcmp(hash, CEF_API_HASH_PLATFORM) != 0) {
        FreeLibrary(mod);
        artery_cef_push_init_failed(-5, "api_hash");
        return -5;
    }
    g_cef.libcef_mod = mod;
    g_cef.fn = fn;
    g_cef.parent_hwnd = parent;
    g_cef.mt_loop = 0u;
    if (!artery_cef_host_init(parent)) {
        FreeLibrary(mod); g_cef.libcef_mod = NULL;
        memset(&g_cef.fn, 0, sizeof(g_cef.fn)); g_cef.parent_hwnd = NULL;
        artery_cef_push_init_failed(-8, "host_window");
        return -8;
    }
    InterlockedExchange(&g_cef.shutting_down, 0);
    InterlockedExchange(&g_cef.pump_posted, 0);
    InterlockedExchange64(&g_cef.next_pump_ms, 0);
    InterlockedExchange64(&g_cef.last_pump_ms, (LONGLONG)GetTickCount64());
    artery_cef_osr_init(parent);
    artery_cef_init_handlers();

    WCHAR *wuser = utf8_to_wide_alloc(user_data_utf8, user_data_len);
    cef_settings_t settings = {
        .size = sizeof(cef_settings_t), .no_sandbox = 1,
        .external_message_pump = 1, .windowless_rendering_enabled = (int)artery_cef_osr_enabled(),
        .log_severity = LOGSEVERITY_DISABLE, .background_color = 0xFF0E0E10u,
        .browser_subprocess_path = cef_str_view_w(sub_path),
        .resources_dir_path = cef_str_view_w(cef_dir),
        .locales_dir_path = cef_str_view_w(loc_path),
    };
    if (wuser) { settings.root_cache_path = cef_str_view_w(wuser); settings.cache_path = cef_str_view_w(wuser); }
    cef_main_args_t main_args = { .instance = GetModuleHandleW(NULL) };
    int ok = g_cef.fn.initialize(&main_args, &settings, artery_cef_get_app(), NULL);
    if (wuser) HeapFree(GetProcessHeap(), 0, wuser);
    if (!ok) {
        artery_cef_osr_destroy();
        artery_cef_host_destroy();
        FreeLibrary(mod); g_cef.libcef_mod = NULL; g_cef.mt_loop = 0u;
        memset(&g_cef.fn, 0, sizeof(g_cef.fn)); g_cef.parent_hwnd = NULL;
        artery_cef_push_init_failed(-6, "cef_initialize");
        return -6;
    }
    InterlockedExchange(&g_cef.initialized, 1); g_cef.last_error = 0;
    artery_cef_push_event(ARTERY_CEF_EVT_READY, 0u, NULL, 0u);
    return 0;
}

static void pump_shutdown_step(void) {
    MSG msg;
    for (int n = 0; n < 64 && PeekMessageW(&msg, NULL, 0u, 0u, PM_REMOVE); n++) {
        if (msg.message != WM_QUIT) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    }
    artery_cef_drain_deferred_closes();
    if (!g_cef.mt_loop && g_cef.fn.do_message_loop_work) g_cef.fn.do_message_loop_work();
    Sleep(5);
}

void artery_cef_shutdown(void) {
    InterlockedExchange(&g_cef.shutting_down, 1);
    if (InterlockedCompareExchange(&g_cef.initialized, 0, 0)) {
        artery_cef_close_all_tabs();
        for (int i = 0; i < 300 && artery_cef_any_tab_alive(); i++) pump_shutdown_step();
        for (int i = 0; i < 5; i++) pump_shutdown_step();
        if (g_cef.fn.shutdown) g_cef.fn.shutdown();
    }
    InterlockedExchange(&g_cef.initialized, 0);
    InterlockedExchange(&g_cef.pump_posted, 0);
    InterlockedExchange64(&g_cef.next_pump_ms, 0);
    InterlockedExchange64(&g_cef.last_pump_ms, 0);
    g_cef.mt_loop = 0u;
    artery_cef_osr_destroy();
    artery_cef_host_destroy();
    g_cef.parent_hwnd = NULL;
    AcquireSRWLockExclusive(&g_cef.tab_lock);
    g_cef.has_active = 0u; g_cef.active_slot = 0u;
    memset(g_cef.tabs, 0, sizeof(g_cef.tabs));
    ReleaseSRWLockExclusive(&g_cef.tab_lock);
    // Keep libcef.dll mapped after cef_shutdown: Chromium registers process-lifetime hooks.
    g_cef.libcef_mod = NULL;
    memset(&g_cef.fn, 0, sizeof(g_cef.fn)); g_cef.last_error = 0;
}

void artery_cef_set_eco_profile(uint32_t eco) { g_cef.eco_profile = eco ? 1u : 0u; }
void artery_cef_trim_memory(void) {
    (void)SetProcessWorkingSetSizeEx(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1, 0u);
}
int32_t artery_cef_last_error(void) { return g_cef.last_error; }
