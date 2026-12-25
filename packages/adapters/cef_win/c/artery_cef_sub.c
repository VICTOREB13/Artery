// Minimal CEF subprocess host (renderer/gpu/utility) with dynamic libcef.dll load.
#include <windows.h>
#include <stdint.h>
#include <wchar.h>

#include "include/cef_api_hash.h"
#include "include/capi/cef_app_capi.h"

typedef const char *(CEF_EXPORT *CefApiHashFn)(int version, int entry);
typedef int (CEF_EXPORT *CefExecuteProcessFn)(const cef_main_args_t *args,
                                              cef_app_t *application,
                                              void *windows_sandbox_info);

static int load_sibling_libcef(HMODULE *out_mod,
                               CefApiHashFn *out_hash,
                               CefExecuteProcessFn *out_exec) {
    WCHAR path[1024];
    DWORD len = GetModuleFileNameW(NULL, path, 1024u);
    if (len == 0u || len >= 1024u) {
        return 0;
    }
    WCHAR *sep = NULL;
    for (DWORD i = len; i > 0u; i--) {
        if (path[i - 1u] == L'\\' || path[i - 1u] == L'/') {
            sep = &path[i];
            break;
        }
    }
    const WCHAR *dll = L"libcef.dll";
    size_t dll_len = wcslen(dll);
    if (!sep || (size_t)(sep - path) + dll_len + 1u > 1024u) {
        return 0;
    }
    memcpy(sep, dll, (dll_len + 1u) * sizeof(WCHAR));
    HMODULE mod = LoadLibraryExW(path, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!mod) {
        return 0;
    }
    CefApiHashFn fn_hash = (CefApiHashFn)(void *)GetProcAddress(mod, "cef_api_hash");
    CefExecuteProcessFn fn_exec = (CefExecuteProcessFn)(void *)GetProcAddress(
        mod, "cef_execute_process");
    if (!fn_hash || !fn_exec) {
        FreeLibrary(mod);
        return 0;
    }
    *out_mod = mod;
    *out_hash = fn_hash;
    *out_exec = fn_exec;
    return 1;
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE prev, LPWSTR cmdline, int show) {
    (void)prev;
    (void)cmdline;
    (void)show;
    HMODULE mod = NULL;
    CefApiHashFn fn_hash = NULL;
    CefExecuteProcessFn fn_exec = NULL;
    if (!load_sibling_libcef(&mod, &fn_hash, &fn_exec)) {
        return 1;
    }
    (void)fn_hash(CEF_API_VERSION, 0);
    cef_main_args_t main_args = { .instance = instance };
    int code = fn_exec(&main_args, NULL, NULL);
    FreeLibrary(mod);
    return code >= 0 ? code : 0;
}
