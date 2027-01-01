#include "artery_audit_win.h"

#ifndef PW_CLIENTONLY
#define PW_CLIENTONLY 0x00000001u
#endif
#ifndef PW_RENDERFULLCONTENT
#define PW_RENDERFULLCONTENT 0x00000002u
#endif
#ifndef MAPVK_VK_TO_VSC
#define MAPVK_VK_TO_VSC 0u
#endif
#define WM_ARTERY_CEF_OSR_WHEEL (WM_APP + 0x43u)
#define MAX_OSR_W 1920u
#define MAX_OSR_H 1200u
#define MAX_OSR_BYTES (MAX_OSR_W * MAX_OSR_H * 4u)

typedef BOOL(WINAPI *SetDpiCtxFn)(HANDLE);
typedef UINT(WINAPI *GetDpiWinFn)(HWND);

typedef struct {
    volatile LONG seq;
    uint32_t bounds_x;
    uint32_t bounds_y;
    uint32_t width;
    uint32_t height;
    uint32_t visible;
    uint8_t  bgra[];
} ArteryOsrShm;

static UINT resolve_dpi_for_window(HWND hwnd) {
    static GetDpiWinFn fn = NULL;
    static int resolved = 0;
    if (!resolved) {
        HMODULE u = GetModuleHandleW(L"user32.dll");
        if (u) { fn = (GetDpiWinFn)(void *)GetProcAddress(u, "GetDpiForWindow"); }
        resolved = 1;
    }
    UINT dpi = fn ? fn(hwnd) : 0u;
    return dpi > 0u ? dpi : 96u;
}

static void composite_osr_shm(HWND hwnd, uint8_t *out_rgb, int32_t cw, int32_t ch) {
    if (!hwnd || !out_rgb || cw <= 0 || ch <= 0) { return; }
    DWORD wpid = 0u;
    GetWindowThreadProcessId(hwnd, &wpid);
    if (!wpid) { return; }
    WCHAR name[64];
    wsprintfW(name, L"Local\\ArteryCefOsr_%u", (unsigned int)wpid);
    HANDLE hmap = OpenFileMappingW(FILE_MAP_READ, FALSE, name);
    if (!hmap) { return; }
    const ArteryOsrShm *shm = (const ArteryOsrShm *)MapViewOfFile(hmap, FILE_MAP_READ, 0u, 0u, 0u);
    if (!shm) { CloseHandle(hmap); return; }
    MEMORY_BASIC_INFORMATION mbi;
    if (VirtualQuery(shm, &mbi, sizeof(mbi)) == 0 || mbi.RegionSize < sizeof(ArteryOsrShm)) {
        UnmapViewOfFile(shm);
        CloseHandle(hmap);
        return;
    }
    for (int attempt = 0; attempt < 8; attempt++) {
        LONG s1 = shm->seq;
        MemoryBarrier();
        if ((s1 & 1) != 0) { Sleep(2u); continue; }
        uint32_t bx = shm->bounds_x;
        uint32_t by = shm->bounds_y;
        uint32_t ow = shm->width;
        uint32_t oh = shm->height;
        uint32_t vis = shm->visible;
        MemoryBarrier();
        if (shm->seq != s1) { Sleep(1u); continue; }
        if (vis == 0u || ow == 0u || oh == 0u || ow > MAX_OSR_W || oh > MAX_OSR_H) { break; }
        uint64_t osr_bytes = (uint64_t)ow * (uint64_t)oh * 4ULL;
        if (osr_bytes > MAX_OSR_BYTES || sizeof(ArteryOsrShm) + osr_bytes > (uint64_t)mbi.RegionSize) {
            break;
        }
        if (bx < (uint32_t)cw && by < (uint32_t)ch) {
            uint32_t max_w = (uint32_t)cw - bx;
            uint32_t max_h = (uint32_t)ch - by;
            uint32_t copy_w = ow < max_w ? ow : max_w;
            uint32_t copy_h = oh < max_h ? oh : max_h;
            for (uint32_t y = 0u; y < copy_h; y++) {
                const uint8_t *src = shm->bgra + (uint64_t)y * (uint64_t)ow * 4ULL;
                uint8_t *dst = out_rgb + (((uint64_t)(by + y) * (uint64_t)cw) + (uint64_t)bx) * 3ULL;
                for (uint32_t x = 0u; x < copy_w; x++) {
                    dst[x * 3u] = src[x * 4u + 2u];
                    dst[x * 3u + 1u] = src[x * 4u + 1u];
                    dst[x * 3u + 2u] = src[x * 4u];
                }
            }
        }
        MemoryBarrier();
        LONG s2 = shm->seq;
        if (s1 == s2) { break; }
        Sleep(1u);
    }
    UnmapViewOfFile(shm);
    CloseHandle(hmap);
}

void artery_audit_win_enable_dpi(void) {
    HMODULE u = GetModuleHandleW(L"user32.dll");
    if (u) {
        SetDpiCtxFn fn = (SetDpiCtxFn)(void *)GetProcAddress(u, "SetProcessDpiAwarenessContext");
        if (fn && fn((HANDLE)(intptr_t)-4)) { return; }
    }
    SetProcessDPIAware();
}

int32_t artery_audit_win_client_geom(
    uint64_t hwnd_u64, int32_t *out_sx, int32_t *out_sy,
    int32_t *out_cw, int32_t *out_ch, uint32_t *out_dpi) {
    if (hwnd_u64 == 0u || !out_sx || !out_sy || !out_cw || !out_ch || !out_dpi) { return -1; }
    HWND hwnd = (HWND)(uintptr_t)hwnd_u64;
    RECT rc;
    if (!GetClientRect(hwnd, &rc)) { return -2; }
    POINT pt = { 0, 0 };
    ClientToScreen(hwnd, &pt);
    int32_t cw = rc.right - rc.left, ch = rc.bottom - rc.top;
    *out_sx = pt.x;
    *out_sy = pt.y;
    *out_cw = cw > 0 ? cw : 1;
    *out_ch = ch > 0 ? ch : 1;
    *out_dpi = resolve_dpi_for_window(hwnd);
    return 0;
}

uint32_t artery_audit_win_is_occluded(uint64_t hwnd_u64, uint32_t root_pid) {
    (void)hwnd_u64;
    (void)root_pid;
    /* Capture is strictly off-screen via PrintWindow; desktop occlusion never applies. */
    return 0u;
}

int32_t artery_audit_win_capture_rgb(
    uint64_t hwnd_u64, uint32_t composite_owned,
    uint8_t *out_rgb, uint64_t cap_bytes, uint32_t *out_w, uint32_t *out_h) {
    if (!out_rgb || !out_w || !out_h || hwnd_u64 == 0u) { return -1; }
    int32_t sx = 0, sy = 0, cw = 1, ch = 1;
    uint32_t dpi = 96u;
    if (artery_audit_win_client_geom(hwnd_u64, &sx, &sy, &cw, &ch, &dpi) != 0) { return -1; }
    uint64_t need_rgb = (uint64_t)cw * (uint64_t)ch * 3ULL;
    *out_w = (uint32_t)cw;
    *out_h = (uint32_t)ch;
    if (need_rgb > cap_bytes) { return -2; }
    HWND hwnd = (HWND)(uintptr_t)hwnd_u64;
    HDC src_dc = GetDC(hwnd);
    if (!src_dc) { return -3; }
    HDC mem_dc = CreateCompatibleDC(src_dc);
    HBITMAP bmp = mem_dc ? CreateCompatibleBitmap(src_dc, cw, ch) : NULL;
    HGDIOBJ old = (mem_dc && bmp) ? SelectObject(mem_dc, bmp) : NULL;
    int32_t rc = -4;
    uint8_t *bgra = NULL;
    if (!mem_dc || !bmp || !old) { goto cleanup; }
    BOOL cap_ok = PrintWindow(hwnd, mem_dc, PW_CLIENTONLY | PW_RENDERFULLCONTENT)
        || PrintWindow(hwnd, mem_dc, PW_RENDERFULLCONTENT);
    if (!cap_ok) { rc = -5; goto cleanup; }
    SelectObject(mem_dc, old);
    old = NULL;
    BITMAPINFO bmi;
    ZeroMemory(&bmi, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = cw;
    bmi.bmiHeader.biHeight = -ch;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    uint64_t bgra_bytes = (uint64_t)cw * (uint64_t)ch * 4ULL;
    bgra = (uint8_t *)HeapAlloc(GetProcessHeap(), 0u, (SIZE_T)bgra_bytes);
    if (!bgra) { rc = -6; goto cleanup; }
    if (GetDIBits(mem_dc, bmp, 0u, (UINT)ch, bgra, &bmi, DIB_RGB_COLORS) == 0) { rc = -7; goto cleanup; }
    uint64_t n_px = (uint64_t)cw * (uint64_t)ch;
    for (uint64_t i = 0u; i < n_px; i++) {
        out_rgb[i * 3u] = bgra[i * 4u + 2u];
        out_rgb[i * 3u + 1u] = bgra[i * 4u + 1u];
        out_rgb[i * 3u + 2u] = bgra[i * 4u];
    }
    if (composite_owned != 0u) {
        composite_osr_shm(hwnd, out_rgb, cw, ch);
    }
    rc = 0;

cleanup:
    if (bgra) { HeapFree(GetProcessHeap(), 0u, bgra); }
    if (old && mem_dc) { SelectObject(mem_dc, old); }
    if (bmp) { DeleteObject(bmp); }
    if (mem_dc) { DeleteDC(mem_dc); }
    ReleaseDC(hwnd, src_dc);
    return rc;
}

void artery_audit_win_click_logical(uint64_t hwnd_u64, float lx, float ly) {
    int32_t sx = 0, sy = 0, cw = 1, ch = 1;
    uint32_t dpi = 96u;
    if (artery_audit_win_client_geom(hwnd_u64, &sx, &sy, &cw, &ch, &dpi) != 0) { return; }
    HWND hwnd = (HWND)(uintptr_t)hwnd_u64;
    float scale = (float)dpi / 96.0f;
    int px = (int)(lx * scale + 0.5f), py = (int)(ly * scale + 0.5f);
    LPARAM lp = MAKELPARAM((WORD)(int16_t)px, (WORD)(int16_t)py);
    PostMessageW(hwnd, WM_MOUSEMOVE, 0u, lp);
    Sleep(25u);
    PostMessageW(hwnd, WM_LBUTTONDOWN, MK_LBUTTON, lp);
    Sleep(25u);
    PostMessageW(hwnd, WM_LBUTTONUP, 0u, lp);
}

void artery_audit_win_press_key(uint64_t hwnd_u64, uint8_t vk, uint32_t with_ctrl) {
    if (hwnd_u64 == 0u) { return; }
    HWND hwnd = (HWND)(uintptr_t)hwnd_u64;
    UINT scan = MapVirtualKeyW((UINT)vk, MAPVK_VK_TO_VSC);
    LPARAM down_lp = (LPARAM)(((uint32_t)scan << 16) | 1u);
    LPARAM up_lp = (LPARAM)(0xC0000001u | ((uint32_t)scan << 16));
    /* Non-intrusive focus notification so NonActivating panels render keyboard focus rings. */
    PostMessageW(hwnd, WM_SETFOCUS, 0u, 0);
    /* Note: pkg/ui reads GetKeyState(VK_CONTROL), which posted messages do not update
     * across threads; posting VK_CONTROL keeps input strictly non-intrusive. */
    if (with_ctrl != 0u) {
        UINT cscan = MapVirtualKeyW(VK_CONTROL, MAPVK_VK_TO_VSC);
        PostMessageW(hwnd, WM_KEYDOWN, VK_CONTROL, (LPARAM)(((uint32_t)cscan << 16) | 1u));
    }
    PostMessageW(hwnd, WM_KEYDOWN, (WPARAM)vk, down_lp);
    Sleep(20u);
    PostMessageW(hwnd, WM_KEYUP, (WPARAM)vk, up_lp);
    if (with_ctrl != 0u) {
        UINT cscan = MapVirtualKeyW(VK_CONTROL, MAPVK_VK_TO_VSC);
        PostMessageW(hwnd, WM_KEYUP, VK_CONTROL, (LPARAM)(0xC0000001u | ((uint32_t)cscan << 16)));
    }
}

void artery_audit_win_post_wheel(uint64_t hwnd_u64, int32_t sx, int32_t sy, int32_t delta) {
    (void)sx;
    (void)sy;
    if (hwnd_u64 != 0u) {
        PostMessageW((HWND)(uintptr_t)hwnd_u64, WM_ARTERY_CEF_OSR_WHEEL, (WPARAM)(intptr_t)delta, 0);
    }
}
