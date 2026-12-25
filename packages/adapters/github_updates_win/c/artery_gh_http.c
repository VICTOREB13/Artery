#include "artery_gh.h"
#include <winhttp.h>
#include <wchar.h>
#include <stdio.h>

#define ARTERY_GH_USER_AGENT    L"Artery/0.3.1 (Victor Engineer)"
#define ARTERY_GH_MAX_JSON      (256u * 1024u)
#define ARTERY_GH_MAX_ZIP       (128u * 1024u * 1024u)
#define ARTERY_GH_MAX_REDIRECTS 5
#define ARTERY_GH_URL_MAX       4096u

static HINTERNET open_session(void) {
    HINTERNET h = WinHttpOpen(
        ARTERY_GH_USER_AGENT, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0u);
    if (!h) {
        h = WinHttpOpen(
            ARTERY_GH_USER_AGENT, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
            WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0u);
    }
    if (h) {
        WinHttpSetTimeouts(h, 5000, 5000, 10000, 10000);
    }
    return h;
}

static int32_t is_safe_slug(const uint8_t *s, uint64_t len) {
    if (!s || len == 0u || len > 128u) { return 0; }
    for (uint64_t i = 0u; i < len; i++) {
        uint8_t c = s[i];
        int ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                 (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.';
        if (!ok) { return 0; }
    }
    return 1;
}

static int32_t is_safe_arg(const uint8_t *s, uint64_t len) {
    if (!s || len == 0u || len > 1024u) { return 0; }
    for (uint64_t i = 0u; i < len; i++) {
        if (s[i] == '"' || s[i] == '\r' || s[i] == '\n' || s[i] == 0u) { return 0; }
    }
    return 1;
}

static void add_auth_header(HINTERNET hReq, const uint8_t *token, uint64_t token_len) {
    if (!token || token_len == 0u || token_len > 512u) { return; }
    WCHAR *wtok = artery_gh_utf8_to_wide(token, token_len);
    if (!wtok) { return; }
    WCHAR hdr[640];
    int n = swprintf_s(hdr, 640u, L"Authorization: Bearer %s\r\n", wtok);
    artery_gh_free_wide(wtok);
    if (n > 0) {
        WinHttpAddRequestHeaders(hReq, hdr, (DWORD)n, WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE);
    }
}

static int32_t query_status(HINTERNET hReq) {
    DWORD status = 0u;
    DWORD sz = sizeof(status);
    if (!WinHttpQueryHeaders(
            hReq, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
            WINHTTP_HEADER_NAME_BY_INDEX, &status, &sz, WINHTTP_NO_HEADER_INDEX)) {
        return 0;
    }
    return (int32_t)status;
}

int32_t artery_gh_get_latest(
    const uint8_t *owner, uint64_t owner_len,
    const uint8_t *repo, uint64_t repo_len,
    const uint8_t *token, uint64_t token_len,
    uint8_t *out_buf, uint64_t out_cap,
    uint64_t *out_len, int32_t *out_status) {
    if (out_len) { *out_len = 0u; }
    if (out_status) { *out_status = 0; }
    if (!is_safe_slug(owner, owner_len) || !is_safe_slug(repo, repo_len) ||
        !out_buf || out_cap == 0u || !out_len || !out_status) {
        return -1;
    }
    WCHAR *wowner = artery_gh_utf8_to_wide(owner, owner_len);
    WCHAR *wrepo = artery_gh_utf8_to_wide(repo, repo_len);
    WCHAR path[320];
    int pn = (wowner && wrepo) ? swprintf_s(path, 320u, L"/repos/%s/%s/releases/latest", wowner, wrepo) : -1;
    artery_gh_free_wide(wowner);
    artery_gh_free_wide(wrepo);
    if (pn <= 0) { return -2; }

    HINTERNET hSess = open_session();
    if (!hSess) { return -3; }
    HINTERNET hConn = WinHttpConnect(hSess, L"api.github.com", INTERNET_DEFAULT_HTTPS_PORT, 0u);
    HINTERNET hReq = hConn ? WinHttpOpenRequest(
        hConn, L"GET", path, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE) : NULL;
    int32_t rc = -4;
    if (!hReq) { goto cleanup; }

    LPCWSTR hdrs = L"Accept: application/vnd.github+json\r\nX-GitHub-Api-Version: 2022-11-28\r\n";
    WinHttpAddRequestHeaders(hReq, hdrs, (DWORD)-1L, WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE);
    add_auth_header(hReq, token, token_len);
    if (!WinHttpSendRequest(hReq, WINHTTP_NO_ADDITIONAL_HEADERS, 0u, NULL, 0u, 0u, 0u) ||
        !WinHttpReceiveResponse(hReq, NULL)) {
        rc = -5;
        goto cleanup;
    }
    *out_status = query_status(hReq);
    uint64_t limit = out_cap < ARTERY_GH_MAX_JSON ? out_cap : ARTERY_GH_MAX_JSON;
    uint64_t total = 0u;
    for (;;) {
        DWORD avail = 0u;
        if (!WinHttpQueryDataAvailable(hReq, &avail)) { rc = -6; goto cleanup; }
        if (avail == 0u) { break; }
        if (total + avail > limit) { rc = -7; goto cleanup; }
        DWORD got = 0u;
        if (!WinHttpReadData(hReq, out_buf + total, avail, &got)) { rc = -8; goto cleanup; }
        total += (uint64_t)got;
    }
    *out_len = total;
    rc = 0;

cleanup:
    if (hReq) { WinHttpCloseHandle(hReq); }
    if (hConn) { WinHttpCloseHandle(hConn); }
    WinHttpCloseHandle(hSess);
    return rc;
}

static int32_t crack_https_url(
    const WCHAR *url, WCHAR *host, DWORD host_cap, INTERNET_PORT *port, WCHAR *path, DWORD path_cap) {
    URL_COMPONENTS uc;
    ZeroMemory(&uc, sizeof(uc));
    uc.dwStructSize = sizeof(uc);
    uc.lpszHostName = host;
    uc.dwHostNameLength = host_cap;
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = path_cap;
    if (!WinHttpCrackUrl(url, 0u, 0u, &uc)) { return -1; }
    if (uc.nScheme != INTERNET_SCHEME_HTTPS || uc.dwHostNameLength == 0u) { return -2; }
    *port = uc.nPort;
    return 0;
}

static int32_t stream_body_to_file(HINTERNET hReq, const WCHAR *wdest) {
    HANDLE hFile = CreateFileW(wdest, GENERIC_WRITE, 0u, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) { return -10; }
    BYTE *buf = (BYTE *)HeapAlloc(GetProcessHeap(), 0u, 65536u);
    if (!buf) { CloseHandle(hFile); DeleteFileW(wdest); return -11; }
    uint64_t total = 0u;
    int32_t rc = 0;
    for (;;) {
        DWORD avail = 0u;
        if (!WinHttpQueryDataAvailable(hReq, &avail)) { rc = -12; break; }
        if (avail == 0u) { break; }
        DWORD want = avail > 65536u ? 65536u : avail;
        DWORD got = 0u;
        if (!WinHttpReadData(hReq, buf, want, &got)) { rc = -13; break; }
        if (got == 0u) { break; }
        total += (uint64_t)got;
        if (total > ARTERY_GH_MAX_ZIP) { rc = -14; break; }
        DWORD wrote = 0u;
        if (!WriteFile(hFile, buf, got, &wrote, NULL) || wrote != got) { rc = -15; break; }
    }
    HeapFree(GetProcessHeap(), 0u, buf);
    CloseHandle(hFile);
    if (rc != 0) { DeleteFileW(wdest); }
    return rc;
}

int32_t artery_gh_download_file(
    const uint8_t *url, uint64_t url_len,
    const uint8_t *token, uint64_t token_len,
    const uint8_t *dest_path, uint64_t dest_len,
    int32_t *out_status) {
    if (out_status) { *out_status = 0; }
    if (!url || url_len == 0u || !dest_path || dest_len == 0u || !out_status) { return -1; }
    WCHAR *wurl_init = artery_gh_utf8_to_wide(url, url_len);
    WCHAR *wdest = artery_gh_utf8_to_wide(dest_path, dest_len);
    if (!wurl_init || !wdest) { artery_gh_free_wide(wurl_init); artery_gh_free_wide(wdest); return -2; }
    WCHAR cur_url[ARTERY_GH_URL_MAX];
    wcscpy_s(cur_url, ARTERY_GH_URL_MAX, wurl_init);
    artery_gh_free_wide(wurl_init);

    HINTERNET hSess = open_session();
    if (!hSess) { artery_gh_free_wide(wdest); return -3; }
    int32_t rc = -4;
    for (int hop = 0; hop <= ARTERY_GH_MAX_REDIRECTS; hop++) {
        WCHAR host[256];
        WCHAR path[ARTERY_GH_URL_MAX];
        INTERNET_PORT port = INTERNET_DEFAULT_HTTPS_PORT;
        if (crack_https_url(cur_url, host, 256u, &port, path, ARTERY_GH_URL_MAX) != 0) { rc = -4; break; }
        HINTERNET hConn = WinHttpConnect(hSess, host, port, 0u);
        HINTERNET hReq = hConn ? WinHttpOpenRequest(
            hConn, L"GET", path, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE) : NULL;
        if (!hReq) {
            if (hConn) { WinHttpCloseHandle(hConn); }
            rc = -5;
            break;
        }
        DWORD disable = WINHTTP_DISABLE_REDIRECTS;
        WinHttpSetOption(hReq, WINHTTP_OPTION_DISABLE_FEATURE, &disable, sizeof(disable));
        if (_wcsicmp(host, L"api.github.com") == 0) {
            WinHttpAddRequestHeaders(hReq, L"Accept: application/octet-stream\r\n", (DWORD)-1L,
                WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE);
            add_auth_header(hReq, token, token_len);
        }
        BOOL ok = WinHttpSendRequest(hReq, WINHTTP_NO_ADDITIONAL_HEADERS, 0u, NULL, 0u, 0u, 0u) &&
                  WinHttpReceiveResponse(hReq, NULL);
        if (!ok) { WinHttpCloseHandle(hReq); WinHttpCloseHandle(hConn); rc = -6; break; }
        int32_t st = query_status(hReq);
        *out_status = st;
        if (st == 301 || st == 302 || st == 303 || st == 307 || st == 308) {
            DWORD loc_bytes = sizeof(cur_url) - sizeof(WCHAR);
            BOOL got_loc = WinHttpQueryHeaders(
                hReq, WINHTTP_QUERY_LOCATION, WINHTTP_HEADER_NAME_BY_INDEX,
                cur_url, &loc_bytes, WINHTTP_NO_HEADER_INDEX);
            WinHttpCloseHandle(hReq);
            WinHttpCloseHandle(hConn);
            if (!got_loc || hop == ARTERY_GH_MAX_REDIRECTS) { rc = -7; break; }
            cur_url[ARTERY_GH_URL_MAX - 1u] = L'\0';
            continue;
        }
        rc = (st == 200) ? stream_body_to_file(hReq, wdest) : 0;
        WinHttpCloseHandle(hReq);
        WinHttpCloseHandle(hConn);
        break;
    }
    WinHttpCloseHandle(hSess);
    artery_gh_free_wide(wdest);
    return rc;
}

int32_t artery_gh_launch_updater(
    const uint8_t *script_path, uint64_t script_len,
    const uint8_t *zip_path, uint64_t zip_len,
    const uint8_t *target_dir, uint64_t target_len,
    uint32_t pid) {
    if (!is_safe_arg(script_path, script_len) ||
        !is_safe_arg(zip_path, zip_len) ||
        !is_safe_arg(target_dir, target_len)) {
        return -1;
    }
    WCHAR *ws = artery_gh_utf8_to_wide(script_path, script_len);
    WCHAR *wz = artery_gh_utf8_to_wide(zip_path, zip_len);
    WCHAR *wt = artery_gh_utf8_to_wide(target_dir, target_len);
    WCHAR cmd[4096];
    int n = (ws && wz && wt) ? swprintf_s(
        cmd, 4096u,
        L"powershell.exe -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File \"%s\" -ZipPath \"%s\" -TargetDir \"%s\" -Pid %u",
        ws, wz, wt, pid) : -1;
    artery_gh_free_wide(ws);
    artery_gh_free_wide(wz);
    artery_gh_free_wide(wt);
    if (n <= 0) { return -2; }

    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    ZeroMemory(&pi, sizeof(pi));
    si.cb = sizeof(si);
    if (!CreateProcessW(NULL, cmd, NULL, NULL, FALSE,
            CREATE_NO_WINDOW | DETACHED_PROCESS, NULL, NULL, &si, &pi)) {
        return -3;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return 0;
}

uint32_t artery_gh_current_pid(void) {
    return (uint32_t)GetCurrentProcessId();
}
