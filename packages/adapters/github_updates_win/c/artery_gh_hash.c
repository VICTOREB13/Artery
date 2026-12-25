#include "artery_gh.h"
#include <bcrypt.h>

#define ARTERY_GH_HASH_CHUNK 65536u
#define ARTERY_GH_READ_MAX   65536u

WCHAR *artery_gh_utf8_to_wide(const uint8_t *utf8, uint64_t len) {
    if (!utf8 || len == 0u || len > 32768u) {
        return NULL;
    }
    int needed = MultiByteToWideChar(CP_UTF8, 0u, (const char *)utf8, (int)len, NULL, 0);
    if (needed <= 0) {
        return NULL;
    }
    SIZE_T bytes = ((SIZE_T)needed + 1u) * sizeof(WCHAR);
    WCHAR *wstr = (WCHAR *)HeapAlloc(GetProcessHeap(), 0u, bytes);
    if (!wstr) {
        return NULL;
    }
    int written = MultiByteToWideChar(CP_UTF8, 0u, (const char *)utf8, (int)len, wstr, needed);
    if (written <= 0) {
        HeapFree(GetProcessHeap(), 0u, wstr);
        return NULL;
    }
    wstr[written] = L'\0';
    return wstr;
}

void artery_gh_free_wide(WCHAR *wstr) {
    if (wstr) {
        HeapFree(GetProcessHeap(), 0u, wstr);
    }
}

int32_t artery_gh_sha256_file(
    const uint8_t *file_path, uint64_t path_len,
    uint8_t *out_hex, uint64_t out_cap) {
    if (!file_path || path_len == 0u || !out_hex || out_cap < 65u) {
        return -1;
    }
    WCHAR *wpath = artery_gh_utf8_to_wide(file_path, path_len);
    if (!wpath) {
        return -2;
    }
    HANDLE hFile = CreateFileW(
        wpath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    artery_gh_free_wide(wpath);
    if (hFile == INVALID_HANDLE_VALUE) {
        return -3;
    }

    BCRYPT_ALG_HANDLE hAlg = NULL;
    BCRYPT_HASH_HANDLE hHash = NULL;
    PUCHAR hash_obj = NULL;
    PUCHAR io_buf = NULL;
    int32_t rc = -4;

    if (BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, NULL, 0u) < 0) {
        goto cleanup;
    }
    DWORD obj_len = 0u;
    DWORD cb_data = 0u;
    if (BCryptGetProperty(hAlg, BCRYPT_OBJECT_LENGTH, (PUCHAR)&obj_len, sizeof(obj_len), &cb_data, 0u) < 0) {
        goto cleanup;
    }
    hash_obj = (PUCHAR)HeapAlloc(GetProcessHeap(), 0u, obj_len);
    io_buf = (PUCHAR)HeapAlloc(GetProcessHeap(), 0u, ARTERY_GH_HASH_CHUNK);
    if (!hash_obj || !io_buf) {
        rc = -5;
        goto cleanup;
    }
    if (BCryptCreateHash(hAlg, &hHash, hash_obj, obj_len, NULL, 0u, 0u) < 0) {
        goto cleanup;
    }
    for (;;) {
        DWORD read_n = 0u;
        if (!ReadFile(hFile, io_buf, ARTERY_GH_HASH_CHUNK, &read_n, NULL)) {
            rc = -6;
            goto cleanup;
        }
        if (read_n == 0u) {
            break;
        }
        if (BCryptHashData(hHash, io_buf, read_n, 0u) < 0) {
            rc = -7;
            goto cleanup;
        }
    }
    uint8_t digest[32];
    if (BCryptFinishHash(hHash, digest, sizeof(digest), 0u) < 0) {
        rc = -8;
        goto cleanup;
    }
    static const uint8_t hex[] = "0123456789abcdef";
    for (int i = 0; i < 32; i++) {
        out_hex[i * 2] = hex[(digest[i] >> 4) & 0x0Fu];
        out_hex[i * 2 + 1] = hex[digest[i] & 0x0Fu];
    }
    out_hex[64] = 0u;
    rc = 0;

cleanup:
    if (hHash) { BCryptDestroyHash(hHash); }
    if (hAlg) { BCryptCloseAlgorithmProvider(hAlg, 0u); }
    if (io_buf) { HeapFree(GetProcessHeap(), 0u, io_buf); }
    if (hash_obj) { HeapFree(GetProcessHeap(), 0u, hash_obj); }
    CloseHandle(hFile);
    return rc;
}

int32_t artery_gh_read_text_file(
    const uint8_t *file_path, uint64_t path_len,
    uint8_t *out_buf, uint64_t out_cap,
    uint64_t *out_len) {
    if (out_len) { *out_len = 0u; }
    if (!file_path || path_len == 0u || !out_buf || out_cap == 0u || !out_len) {
        return -1;
    }
    WCHAR *wpath = artery_gh_utf8_to_wide(file_path, path_len);
    if (!wpath) {
        return -2;
    }
    HANDLE hFile = CreateFileW(
        wpath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    artery_gh_free_wide(wpath);
    if (hFile == INVALID_HANDLE_VALUE) {
        return -3;
    }
    uint64_t limit = out_cap < ARTERY_GH_READ_MAX ? out_cap : ARTERY_GH_READ_MAX;
    uint64_t total = 0u;
    while (total < limit) {
        DWORD want = (DWORD)((limit - total) > 16384u ? 16384u : (limit - total));
        DWORD got = 0u;
        if (!ReadFile(hFile, out_buf + total, want, &got, NULL)) {
            CloseHandle(hFile);
            return -4;
        }
        if (got == 0u) {
            break;
        }
        total += (uint64_t)got;
    }
    CloseHandle(hFile);
    *out_len = total;
    return 0;
}
