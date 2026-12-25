#include "artery_cef.h"
#include <stdlib.h>
#include <string.h>

#define ARTERY_CEF_BL_MAX_HOST  253u
#define ARTERY_CEF_BL_ALLOW_CAP 64u

static const char *const k_cef_builtin_trackers[18] = {
    "doubleclick.net", "googlesyndication.com", "google-analytics.com",
    "googletagmanager.com", "adservice.google.com", "connect.facebook.net",
    "scorecardresearch.com", "taboola.com", "outbrain.com",
    "criteo.com", "hotjar.com", "clarity.ms",
    "segment.io", "mixpanel.com", "sentry.io",
    "adsrvr.org", "pubmatic.com", "rubiconproject.com",
};

static SRWLOCK   g_bl_lock = SRWLOCK_INIT;
static char     *g_bl_buf = NULL;
static char    **g_bl_hosts = NULL;
static uint32_t  g_bl_count = 0u;
static char      g_allow[ARTERY_CEF_BL_ALLOW_CAP][ARTERY_CEF_HOST_MAX];

static char ascii_lower_c(uint8_t c) {
    return (c >= 'A' && c <= 'Z') ? (char)(c + 32u) : (char)c;
}
static int is_valid_host_byte(uint8_t c) { return c > 0x20u && c < 0x7fu; }
static uint32_t is_ws_byte(uint8_t c) { return (c == ' ' || c == '\t' || c == '\r') ? 1u : 0u; }

static int cmp_host_ptr(const void *a, const void *b) {
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

static uint32_t host_matches_suffix_ascii(const char *host, const char *suffix) {
    size_t hlen = strlen(host), slen = strlen(suffix);
    if (hlen < slen || slen == 0u) return 0u;
    size_t off = hlen - slen;
    if (off > 0u && host[off - 1u] != '.') return 0u;
    return (strcmp(host + off, suffix) == 0) ? 1u : 0u;
}

static uint32_t extract_host_u8(const uint8_t *url, uint64_t len,
                                char out[ARTERY_CEF_HOST_MAX]) {
    out[0] = '\0';
    if (!url || len == 0u) return 0u;
    uint64_t start = 0u;
    while (start < len && is_ws_byte(url[start])) start++;
    while (len > start && is_ws_byte(url[len - 1u])) len--;
    if (len - start >= 3u) {
        for (uint64_t i = start; i + 2u < len; i++) {
            uint8_t c = url[i];
            if (c == '/' || c == '?' || c == '#') break;
            if (c == ':' && url[i + 1u] == '/' && url[i + 2u] == '/') { start = i + 3u; break; }
        }
    }
    uint64_t end = len;
    for (uint64_t i = start; i < len; i++) {
        uint8_t c = url[i];
        if (c == '/' || c == '?' || c == '#') { end = i; break; }
    }
    for (uint64_t i = start; i < end; i++) {
        if (url[i] == '@') start = i + 1u;
    }
    if (start < end && url[start] == '[') {
        for (uint64_t i = start + 1u; i < end; i++) {
            if (url[i] == ']') { end = i + 1u; break; }
        }
    } else {
        for (uint64_t i = start; i < end; i++) {
            if (url[i] == ':') { end = i; break; }
        }
    }
    while (end > start && url[end - 1u] == '.') end--;
    uint64_t hlen = end - start;
    if (hlen == 0u || hlen > ARTERY_CEF_BL_MAX_HOST) return 0u;
    for (uint64_t i = 0u; i < hlen; i++) {
        uint8_t c = url[start + i];
        if (!is_valid_host_byte(c)) return 0u;
        out[i] = ascii_lower_c(c);
    }
    out[hlen] = '\0';
    return (uint32_t)hlen;
}

uint32_t artery_cef_extract_host_cef_str(const cef_string_t *url,
                                         char out[ARTERY_CEF_HOST_MAX]) {
    out[0] = '\0';
    if (!url || !url->str || url->length == 0u) return 0u;
    size_t start = 0u;
    for (size_t i = 0u; i < url->length; i++) {
        char16_t c = url->str[i];
        if (c == '/' || c == '?' || c == '#') break;
        if (i + 2u < url->length && c == ':' && url->str[i + 1u] == '/' && url->str[i + 2u] == '/') {
            start = i + 3u;
            break;
        }
    }
    uint8_t tmp[1024];
    size_t n = 0u;
    for (size_t i = start; i < url->length && n < sizeof(tmp); i++) {
        char16_t c = url->str[i];
        if (c == '/' || c == '?' || c == '#') break;
        tmp[n++] = (c < 0x80u) ? (uint8_t)c : 0x80u;
    }
    return extract_host_u8(tmp, (uint64_t)n, out);
}

static uint32_t parse_blocklist_entries(const uint8_t *data, uint64_t len,
                                        char *buf, char **hosts) {
    size_t off = 0u;
    uint32_t count = 0u;
    uint64_t pos = 0u;
    while (pos < len) {
        uint64_t s = pos;
        while (pos < len && data[pos] != '\n') pos++;
        uint64_t e = pos;
        if (pos < len) pos++;
        while (s < e && is_ws_byte(data[s])) s++;
        while (e > s && is_ws_byte(data[e - 1u])) e--;
        while (e > s && data[e - 1u] == '.') e--;
        if (s >= e || data[s] == '#') continue;
        uint64_t hlen = e - s;
        if (hlen == 0u || hlen > ARTERY_CEF_BL_MAX_HOST) continue;
        uint32_t ok = 1u;
        for (uint64_t k = 0u; k < hlen; k++) {
            if (!is_valid_host_byte(data[s + k])) { ok = 0u; break; }
        }
        if (!ok) continue;
        char *dst = buf + off;
        for (uint64_t k = 0u; k < hlen; k++) dst[k] = ascii_lower_c(data[s + k]);
        dst[hlen] = '\0';
        off += (size_t)hlen + 1u;
        hosts[count++] = dst;
    }
    if (count > 1u) {
        qsort(hosts, count, sizeof(char *), cmp_host_ptr);
        uint32_t uniq = 1u;
        for (uint32_t i = 1u; i < count; i++) {
            if (strcmp(hosts[i], hosts[uniq - 1u]) != 0) hosts[uniq++] = hosts[i];
        }
        count = uniq;
    }
    return count;
}

uint32_t artery_cef_load_blocklist(const uint8_t *data, uint64_t len) {
    char *new_buf = NULL;
    char **new_hosts = NULL;
    uint32_t new_count = 0u;
    if (data && len > 0u) {
        size_t cap = 16u;
        for (uint64_t i = 0u; i < len; i++) if (data[i] == '\n') cap++;
        new_buf = (char *)malloc((size_t)len + 1u);
        new_hosts = (char **)malloc(cap * sizeof(char *));
        if (!new_buf || !new_hosts) {
            free(new_buf);
            free(new_hosts);
            return artery_cef_blocklist_size();
        }
        new_count = parse_blocklist_entries(data, len, new_buf, new_hosts);
    }
    AcquireSRWLockExclusive(&g_bl_lock);
    char *old_buf = g_bl_buf;
    char **old_hosts = g_bl_hosts;
    g_bl_buf = new_buf;
    g_bl_hosts = new_hosts;
    g_bl_count = new_count;
    InterlockedExchange(&g_cef.blocklist_count, (LONG)new_count);
    ReleaseSRWLockExclusive(&g_bl_lock);
    free(old_buf);
    free(old_hosts);
    return new_count;
}

static uint32_t is_host_allowlisted_locked(const char *page_host) {
    for (uint32_t i = 0u; i < ARTERY_CEF_BL_ALLOW_CAP; i++) {
        if (g_allow[i][0] != '\0' && host_matches_suffix_ascii(page_host, g_allow[i])) {
            return 1u;
        }
    }
    return 0u;
}

uint32_t artery_cef_is_host_allowlisted(const char *page_host) {
    if (!page_host || page_host[0] == '\0') return 0u;
    AcquireSRWLockShared(&g_bl_lock);
    uint32_t allow = is_host_allowlisted_locked(page_host);
    ReleaseSRWLockShared(&g_bl_lock);
    return allow;
}

void artery_cef_set_allowlisted_host(const uint8_t *host_utf8, uint64_t host_len, uint32_t allow) {
    char host[ARTERY_CEF_HOST_MAX];
    if (extract_host_u8(host_utf8, host_len, host) == 0u) return;
    AcquireSRWLockExclusive(&g_bl_lock);
    int32_t found = -1, empty = -1;
    for (uint32_t i = 0u; i < ARTERY_CEF_BL_ALLOW_CAP; i++) {
        if (g_allow[i][0] == '\0') {
            if (empty < 0) empty = (int32_t)i;
        } else if (strcmp(g_allow[i], host) == 0) {
            found = (int32_t)i;
        }
    }
    if (allow != 0u) {
        if (found < 0 && empty >= 0) memcpy(g_allow[empty], host, strlen(host) + 1u);
    } else if (found >= 0) {
        g_allow[found][0] = '\0';
    }
    ReleaseSRWLockExclusive(&g_bl_lock);
    artery_cef_refresh_tab_allowlists();
}

uint32_t artery_cef_blocklist_size(void) {
    AcquireSRWLockShared(&g_bl_lock);
    uint32_t n = g_bl_count;
    ReleaseSRWLockShared(&g_bl_lock);
    return n;
}

uint32_t artery_cef_is_blocked_host_str(const cef_string_t *req_url, const char *page_host) {
    char req_host[ARTERY_CEF_HOST_MAX];
    if (artery_cef_extract_host_cef_str(req_url, req_host) == 0u) return 0u;
    uint32_t blocked = 0u;
    AcquireSRWLockShared(&g_bl_lock);
    if (page_host && page_host[0] != '\0' && is_host_allowlisted_locked(page_host)) {
        ReleaseSRWLockShared(&g_bl_lock);
        return 0u;
    }
    if (g_bl_count > 0u && g_bl_hosts) {
        for (const char *cur = req_host; cur && cur[0] != '\0'; ) {
            if (bsearch(&cur, g_bl_hosts, g_bl_count, sizeof(char *), cmp_host_ptr) != NULL) {
                blocked = 1u;
                break;
            }
            const char *dot = strchr(cur, '.');
            cur = (dot && dot[1] != '\0') ? (dot + 1) : NULL;
        }
    } else {
        for (size_t d = 0u; d < 18u; d++) {
            if (host_matches_suffix_ascii(req_host, k_cef_builtin_trackers[d])) {
                blocked = 1u;
                break;
            }
        }
    }
    ReleaseSRWLockShared(&g_bl_lock);
    return blocked;
}

void artery_cef_set_tracker_blocking(uint32_t enabled) {
    InterlockedExchange(&g_cef.tracker_blocking, enabled ? 1 : 0);
}

uint64_t artery_cef_blocked_count(void) {
    return (uint64_t)InterlockedCompareExchange64(&g_cef.blocked_count, 0, 0);
}
