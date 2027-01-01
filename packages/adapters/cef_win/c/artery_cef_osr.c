#include "artery_cef.h"
#include <string.h>

#define ARTERY_OSR_MAX_W 1920
#define ARTERY_OSR_MAX_H 1200
#define ARTERY_OSR_MAX_BYTES ((uint64_t)ARTERY_OSR_MAX_W * (uint64_t)ARTERY_OSR_MAX_H * 4ULL)
#define ARTERY_OSR_DEFAULT_W 1040
#define ARTERY_OSR_DEFAULT_H 768

typedef struct ArteryOsrShm {
    volatile LONG seq;      // odd while writing, even when stable
    uint32_t bounds_x;
    uint32_t bounds_y;
    uint32_t width;
    uint32_t height;
    uint32_t visible;
    uint8_t  bgra[];
} ArteryOsrShm;

static uint32_t      g_osr_enabled = 0u;
static HANDLE        g_shm_handle = NULL;
static ArteryOsrShm *g_shm = NULL;

static void CEF_CALLBACK osr_ref_add(cef_base_ref_counted_t *s) { (void)s; }
static int  CEF_CALLBACK osr_ref_rel(cef_base_ref_counted_t *s) { (void)s; return 1; }
static int  CEF_CALLBACK osr_ref_one(cef_base_ref_counted_t *s) { (void)s; return 1; }
static int  CEF_CALLBACK osr_ref_any(cef_base_ref_counted_t *s) { (void)s; return 1; }

static cef_browser_t *osr_snap_active(int32_t *bx, int32_t *by,
                                      int32_t *bw, int32_t *bh, uint32_t *vis) {
    cef_browser_t *b = NULL;
    AcquireSRWLockShared(&g_cef.tab_lock);
    if (bx) *bx = g_cef.bounds_x;
    if (by) *by = g_cef.bounds_y;
    if (bw) *bw = g_cef.bounds_w;
    if (bh) *bh = g_cef.bounds_h;
    if (vis) *vis = g_cef.visible;
    if (g_cef.has_active && g_cef.active_slot < ARTERY_CEF_MAX_TABS) {
        ArteryCefTab *t = &g_cef.tabs[g_cef.active_slot];
        if (t->used && !t->closing && t->browser) {
            t->browser->base.add_ref(&t->browser->base);
            b = t->browser;
        }
    }
    ReleaseSRWLockShared(&g_cef.tab_lock);
    return b;
}

static void CEF_CALLBACK osr_get_view_rect(cef_render_handler_t *self, cef_browser_t *b, cef_rect_t *r) {
    (void)self; (void)b;
    if (!r) return;
    r->x = 0; r->y = 0;
    r->width = g_cef.bounds_w > 0 ? g_cef.bounds_w : ARTERY_OSR_DEFAULT_W;
    r->height = g_cef.bounds_h > 0 ? g_cef.bounds_h : ARTERY_OSR_DEFAULT_H;
}

static int CEF_CALLBACK osr_get_screen_info(cef_render_handler_t *self, cef_browser_t *b,
                                            cef_screen_info_t *info) {
    (void)self; (void)b;
    if (!info) return 0;
    int w = g_cef.bounds_w > 0 ? g_cef.bounds_w : ARTERY_OSR_DEFAULT_W;
    int h = g_cef.bounds_h > 0 ? g_cef.bounds_h : ARTERY_OSR_DEFAULT_H;
    info->size = sizeof(cef_screen_info_t);
    info->device_scale_factor = 1.0f; info->depth = 24;
    info->depth_per_component = 8; info->is_monochrome = 0;
    info->rect = (cef_rect_t){ 0, 0, w, h };
    info->available_rect = info->rect;
    return 1;
}

static void CEF_CALLBACK osr_on_paint(cef_render_handler_t *self, cef_browser_t *b,
                                      cef_paint_element_type_t type, size_t dirty_n,
                                      cef_rect_t const *dirty, const void *buf, int w, int h) {
    (void)self; (void)b; (void)dirty_n; (void)dirty;
    if (type != PET_VIEW || !buf || w <= 0 || h <= 0 || w > ARTERY_OSR_MAX_W || h > ARTERY_OSR_MAX_H || !g_shm) return;
    uint64_t nbytes = (uint64_t)w * (uint64_t)h * 4ULL;
    if (nbytes > ARTERY_OSR_MAX_BYTES) return;
    InterlockedIncrement(&g_shm->seq);
    g_shm->bounds_x = (uint32_t)(g_cef.bounds_x > 0 ? g_cef.bounds_x : 0);
    g_shm->bounds_y = (uint32_t)(g_cef.bounds_y > 0 ? g_cef.bounds_y : 0);
    g_shm->width = (uint32_t)w; g_shm->height = (uint32_t)h;
    g_shm->visible = g_cef.visible;
    memcpy(g_shm->bgra, buf, (size_t)nbytes);
    MemoryBarrier();
    InterlockedIncrement(&g_shm->seq);
}

static cef_render_handler_t g_osr_rh = {
    .base = {
        .size = sizeof(cef_render_handler_t),
        .add_ref = osr_ref_add, .release = osr_ref_rel,
        .has_one_ref = osr_ref_one, .has_at_least_one_ref = osr_ref_any,
    },
    .get_view_rect = osr_get_view_rect,
    .get_screen_info = osr_get_screen_info,
    .on_paint = osr_on_paint,
};

void artery_cef_osr_init(HWND parent) {
    artery_cef_osr_destroy();
    if (!parent || (GetWindowLongPtrW(parent, GWL_EXSTYLE) & WS_EX_NOACTIVATE) == 0) return;
    g_osr_enabled = 1u;
    WCHAR name[64];
    wsprintfW(name, L"Local\\ArteryCefOsr_%lu", (unsigned long)GetCurrentProcessId());
    DWORD total = (DWORD)(sizeof(ArteryOsrShm) + ARTERY_OSR_MAX_BYTES);
    HANDLE h = CreateFileMappingW(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, total, name);
    if (!h || GetLastError() == ERROR_ALREADY_EXISTS) { if (h) CloseHandle(h); return; }
    void *view = MapViewOfFile(h, FILE_MAP_WRITE, 0, 0, total);
    if (!view) {
        CloseHandle(h);
        return;
    }
    g_shm_handle = h;
    g_shm = (ArteryOsrShm *)view;
    memset(g_shm, 0, sizeof(ArteryOsrShm));
}

uint32_t artery_cef_osr_enabled(void) { return g_osr_enabled; }

void artery_cef_osr_sync_bounds(void) {
    if (!g_osr_enabled) return;
    int32_t bx = 0, by = 0;
    uint32_t vis = 0u;
    cef_browser_t *b = osr_snap_active(&bx, &by, NULL, NULL, &vis);
    if (g_shm) {
        InterlockedIncrement(&g_shm->seq);
        g_shm->bounds_x = (uint32_t)(bx > 0 ? bx : 0);
        g_shm->bounds_y = (uint32_t)(by > 0 ? by : 0);
        g_shm->visible = vis;
        MemoryBarrier();
        InterlockedIncrement(&g_shm->seq);
    }
    if (b) {
        cef_browser_host_t *host = b->get_host(b);
        if (host) {
            host->was_resized(host);
            host->was_hidden(host, vis ? 0 : 1);
            host->base.release(&host->base);
        }
        b->base.release(&b->base);
    }
}

cef_render_handler_t *artery_cef_get_render_handler(void) { return &g_osr_rh; }

void artery_cef_osr_send_wheel(int32_t delta_y) {
    if (!g_osr_enabled) return;
    int32_t bw = 0, bh = 0;
    cef_browser_t *b = osr_snap_active(NULL, NULL, &bw, &bh, NULL);
    if (!b) return;
    cef_browser_host_t *host = b->get_host(b);
    if (host) {
        cef_mouse_event_t ev = {
            .x = bw > 0 ? bw / 2 : ARTERY_OSR_DEFAULT_W / 2,
            .y = bh > 0 ? bh / 2 : ARTERY_OSR_DEFAULT_H / 2,
            .modifiers = 0u,
        };
        host->send_mouse_wheel_event(host, &ev, 0, delta_y);
        host->base.release(&host->base);
    }
    b->base.release(&b->base);
}

void artery_cef_osr_destroy(void) {
    if (g_shm) { UnmapViewOfFile(g_shm); g_shm = NULL; }
    if (g_shm_handle) { CloseHandle(g_shm_handle); g_shm_handle = NULL; }
    g_osr_enabled = 0u;
}
