#include "artery_audit_win.h"
#include <tlhelp32.h>
#include <psapi.h>

#define ARTERY_AUDIT_MAX_PIDS 128u
#define ARTERY_AUDIT_MAX_PROCS 4096u
#define ARTERY_AUDIT_ENV_MAX 32768u

WCHAR *artery_audit_utf8_to_wide(const uint8_t *utf8, uint64_t len) {
    if (!utf8 || len == 0u || len > 32768u) { return NULL; }
    int needed = MultiByteToWideChar(CP_UTF8, 0u, (const char *)utf8, (int)len, NULL, 0);
    if (needed <= 0) { return NULL; }
    SIZE_T bytes = ((SIZE_T)needed + 1u) * sizeof(WCHAR);
    WCHAR *wstr = (WCHAR *)HeapAlloc(GetProcessHeap(), 0u, bytes);
    if (!wstr) { return NULL; }
    int written = MultiByteToWideChar(CP_UTF8, 0u, (const char *)utf8, (int)len, wstr, needed);
    if (written <= 0) { HeapFree(GetProcessHeap(), 0u, wstr); return NULL; }
    wstr[written] = L'\0';
    return wstr;
}

void artery_audit_free_wide(WCHAR *wstr) {
    if (wstr) {
        HeapFree(GetProcessHeap(), 0u, wstr);
    }
}

int artery_audit_pid_in_list(uint32_t pid, const uint32_t *pids, uint32_t count) {
    for (uint32_t i = 0u; i < count; i++) {
        if (pids[i] == pid) {
            return 1;
        }
    }
    return 0;
}

typedef struct {
    uint32_t pid;
    uint32_t ppid;
} ProcEdge;

uint32_t artery_audit_collect_pids(uint32_t root_pid, uint32_t *out_pids, uint32_t cap) {
    if (root_pid == 0u || !out_pids || cap == 0u) {
        return 0u;
    }
    out_pids[0] = root_pid;
    uint32_t count = 1u;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0u);
    if (snap == INVALID_HANDLE_VALUE) {
        return count;
    }
    ProcEdge *edges = (ProcEdge *)HeapAlloc(
        GetProcessHeap(), 0u, (SIZE_T)ARTERY_AUDIT_MAX_PROCS * sizeof(ProcEdge));
    uint32_t edge_n = 0u;
    if (edges) {
        PROCESSENTRY32W pe;
        pe.dwSize = sizeof(pe);
        BOOL ok = Process32FirstW(snap, &pe);
        while (ok && edge_n < ARTERY_AUDIT_MAX_PROCS) {
            edges[edge_n].pid = pe.th32ProcessID;
            edges[edge_n].ppid = pe.th32ParentProcessID;
            edge_n++;
            ok = Process32NextW(snap, &pe);
        }
    }
    CloseHandle(snap);
    if (!edges) {
        return count;
    }
    for (uint32_t head = 0u; head < count && count < cap; head++) {
        uint32_t parent = out_pids[head];
        for (uint32_t i = 0u; i < edge_n && count < cap; i++) {
            if (edges[i].ppid == parent &&
                !artery_audit_pid_in_list(edges[i].pid, out_pids, count)) {
                out_pids[count++] = edges[i].pid;
            }
        }
    }
    HeapFree(GetProcessHeap(), 0u, edges);
    return count;
}

uint32_t artery_audit_win_launch(
    const uint8_t *exe, uint64_t exe_len,
    const uint8_t *cmd, uint64_t cmd_len,
    const uint8_t *workdir, uint64_t workdir_len,
    const uint8_t *localappdata, uint64_t localappdata_len) {
    WCHAR *wexe = artery_audit_utf8_to_wide(exe, exe_len);
    WCHAR *wcmd = artery_audit_utf8_to_wide(cmd, cmd_len);
    WCHAR *wwork = workdir_len > 0u ? artery_audit_utf8_to_wide(workdir, workdir_len) : NULL;
    WCHAR *wlocal = localappdata_len > 0u
        ? artery_audit_utf8_to_wide(localappdata, localappdata_len) : NULL;
    if (!wexe || !wcmd) {
        artery_audit_free_wide(wexe);
        artery_audit_free_wide(wcmd);
        artery_audit_free_wide(wwork);
        artery_audit_free_wide(wlocal);
        return 0u;
    }
    WCHAR *prev_local = NULL;
    int had_prev = 0;
    if (wlocal) {
        prev_local = (WCHAR *)HeapAlloc(
            GetProcessHeap(), 0u, (SIZE_T)ARTERY_AUDIT_ENV_MAX * sizeof(WCHAR));
        if (prev_local) {
            DWORD prev_n = GetEnvironmentVariableW(L"LOCALAPPDATA", prev_local, ARTERY_AUDIT_ENV_MAX);
            had_prev = (prev_n > 0u && prev_n < ARTERY_AUDIT_ENV_MAX) ? 1 : 0;
        }
        SetEnvironmentVariableW(L"LOCALAPPDATA", wlocal);
    }
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    ZeroMemory(&pi, sizeof(pi));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_SHOWNOACTIVATE;
    BOOL ok = CreateProcessW(wexe, wcmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, wwork, &si, &pi);
    if (wlocal) {
        SetEnvironmentVariableW(L"LOCALAPPDATA", had_prev ? prev_local : NULL);
        if (prev_local) {
            HeapFree(GetProcessHeap(), 0u, prev_local);
        }
    }
    artery_audit_free_wide(wexe);
    artery_audit_free_wide(wcmd);
    artery_audit_free_wide(wwork);
    artery_audit_free_wide(wlocal);
    if (!ok) {
        return 0u;
    }
    uint32_t pid = pi.dwProcessId;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return pid;
}

typedef struct {
    const uint32_t *pids;
    uint32_t count;
    HWND found;
} FindCtx;

static BOOL CALLBACK enum_find_cb(HWND hwnd, LPARAM lp) {
    FindCtx *ctx = (FindCtx *)lp;
    if (!IsWindowVisible(hwnd)) {
        return TRUE;
    }
    DWORD wpid = 0u;
    GetWindowThreadProcessId(hwnd, &wpid);
    if (!artery_audit_pid_in_list(wpid, ctx->pids, ctx->count)) {
        return TRUE;
    }
    RECT rc;
    if (GetClientRect(hwnd, &rc) && (rc.right - rc.left) >= 400 && (rc.bottom - rc.top) >= 300) {
        ctx->found = hwnd;
        return FALSE;
    }
    return TRUE;
}

uint64_t artery_audit_win_find_window(uint32_t root_pid, uint32_t timeout_ms) {
    if (root_pid == 0u) {
        return 0u;
    }
    ULONGLONG start = GetTickCount64();
    uint32_t pids[ARTERY_AUDIT_MAX_PIDS];
    while ((GetTickCount64() - start) < (ULONGLONG)timeout_ms) {
        uint32_t count = artery_audit_collect_pids(root_pid, pids, ARTERY_AUDIT_MAX_PIDS);
        FindCtx ctx = { pids, count, NULL };
        EnumWindows(enum_find_cb, (LPARAM)&ctx);
        if (ctx.found) {
            LONG_PTR ex = GetWindowLongPtrW(ctx.found, GWL_EXSTYLE);
            SetWindowLongPtrW(ctx.found, GWL_EXSTYLE, (ex & ~WS_EX_TOPMOST) | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW);
            SetWindowPos(ctx.found, HWND_BOTTOM, -8000, -8000, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE | SWP_FRAMECHANGED);
            return (uint64_t)(uintptr_t)ctx.found;
        }
        Sleep(100u);
    }
    return 0u;
}

void artery_audit_win_close_process(uint32_t root_pid, uint64_t hwnd_u64) {
    if (hwnd_u64 != 0u) {
        PostMessageW((HWND)(uintptr_t)hwnd_u64, WM_CLOSE, 0u, 0);
    }
    if (root_pid == 0u) {
        return;
    }
    uint32_t pids[ARTERY_AUDIT_MAX_PIDS];
    uint32_t count = artery_audit_collect_pids(root_pid, pids, ARTERY_AUDIT_MAX_PIDS);
    HANDLE hRoot = OpenProcess(SYNCHRONIZE, FALSE, root_pid);
    if (hRoot) {
        DWORD wr = WaitForSingleObject(hRoot, 2000u);
        CloseHandle(hRoot);
        if (wr == WAIT_OBJECT_0) {
            return;
        }
    }
    uint32_t self_pid = GetCurrentProcessId();
    for (uint32_t i = 0u; i < count; i++) {
        if (pids[i] == 0u || pids[i] == self_pid) {
            continue;
        }
        HANDLE hp = OpenProcess(PROCESS_TERMINATE, FALSE, pids[i]);
        if (hp) {
            TerminateProcess(hp, 1u);
            CloseHandle(hp);
        }
    }
}

int32_t artery_audit_win_sample_tree(
    uint32_t root_pid, uint64_t *out_ws, uint64_t *out_priv, uint64_t *out_cpu_100ns) {
    if (!out_ws || !out_priv || !out_cpu_100ns || root_pid == 0u) {
        return -1;
    }
    uint64_t ws = 0u, priv = 0u, cpu = 0u;
    uint32_t pids[ARTERY_AUDIT_MAX_PIDS];
    uint32_t count = artery_audit_collect_pids(root_pid, pids, ARTERY_AUDIT_MAX_PIDS);
    for (uint32_t i = 0u; i < count; i++) {
        HANDLE hp = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, FALSE, pids[i]);
        if (!hp) {
            hp = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pids[i]);
        }
        if (!hp) {
            continue;
        }
        PROCESS_MEMORY_COUNTERS_EX pmc;
        ZeroMemory(&pmc, sizeof(pmc));
        pmc.cb = sizeof(pmc);
        if (GetProcessMemoryInfo(hp, (PROCESS_MEMORY_COUNTERS *)&pmc, pmc.cb)) {
            ws += (uint64_t)pmc.WorkingSetSize;
            priv += (uint64_t)pmc.PrivateUsage;
        }
        FILETIME ct, et, kt, ut;
        if (GetProcessTimes(hp, &ct, &et, &kt, &ut)) {
            uint64_t k = (((uint64_t)kt.dwHighDateTime) << 32) | (uint64_t)kt.dwLowDateTime;
            uint64_t u = (((uint64_t)ut.dwHighDateTime) << 32) | (uint64_t)ut.dwLowDateTime;
            cpu += k + u;
        }
        CloseHandle(hp);
    }
    *out_ws = ws;
    *out_priv = priv;
    *out_cpu_100ns = cpu;
    return 0;
}

static void remove_dir_rec(const WCHAR *path, int depth) {
    if (!path || depth > 8) {
        return;
    }
    SIZE_T plen = wcslen(path);
    if (plen == 0u || plen > 996u) {
        return;
    }
    WCHAR pattern[1060];
    wsprintfW(pattern, L"%s\\*", path);
    WIN32_FIND_DATAW fd;
    HANDLE hf = FindFirstFileW(pattern, &fd);
    if (hf != INVALID_HANDLE_VALUE) {
        do {
            if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) {
                continue;
            }
            if (plen + wcslen(fd.cFileName) + 2u >= 1000u) {
                continue;
            }
            WCHAR child[1060];
            wsprintfW(child, L"%s\\%s", path, fd.cFileName);
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) {
                RemoveDirectoryW(child);
            } else if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                remove_dir_rec(child, depth + 1);
            } else {
                if (fd.dwFileAttributes & FILE_ATTRIBUTE_READONLY) {
                    SetFileAttributesW(child, fd.dwFileAttributes & ~FILE_ATTRIBUTE_READONLY);
                }
                DeleteFileW(child);
            }
        } while (FindNextFileW(hf, &fd));
        FindClose(hf);
    }
    RemoveDirectoryW(path);
}

void artery_audit_win_remove_dir(const uint8_t *dir, uint64_t dir_len) {
    WCHAR *wdir = artery_audit_utf8_to_wide(dir, dir_len);
    if (wdir) {
        remove_dir_rec(wdir, 0);
        artery_audit_free_wide(wdir);
    }
}
