#include "artery_wv2.h"
#include <math.h>
#include <string.h>

#define ARTERY_DWMWA_USE_IMMERSIVE_DARK_MODE 20u
#define ARTERY_DWMWA_BORDER_COLOR 34u
#define ARTERY_DWMWA_CAPTION_COLOR 35u
#define ARTERY_DWMWA_TEXT_COLOR 36u

typedef HRESULT (WINAPI *ArteryDwmSetAttrFn)(HWND, DWORD, LPCVOID, DWORD);

static HICON g_icon_big = NULL;
static HICON g_icon_small = NULL;

static float clamp01(float v) {
    return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

static float rounded_rect_sdf(float px, float py, float hw, float hh, float r) {
    float qx = fabsf(px) - (hw - r);
    float qy = fabsf(py) - (hh - r);
    float ox = qx > 0.0f ? qx : 0.0f;
    float oy = qy > 0.0f ? qy : 0.0f;
    return sqrtf(ox * ox + oy * oy) + fminf(fmaxf(qx, qy), 0.0f) - r;
}

static void blend_over(float *r, float *g, float *b, float sr, float sg, float sb, float sa) {
    float inv = 1.0f - sa;
    *r = sr * sa + (*r) * inv;
    *g = sg * sa + (*g) * inv;
    *b = sb * sa + (*b) * inv;
}

static uint32_t pack_premul_bgra(float r, float g, float b, float a) {
    float ca = clamp01(a);
    uint32_t ai = (uint32_t)(ca * 255.0f + 0.5f);
    uint32_t ri = (uint32_t)(clamp01(r * ca) * 255.0f + 0.5f);
    uint32_t gi = (uint32_t)(clamp01(g * ca) * 255.0f + 0.5f);
    uint32_t bi = (uint32_t)(clamp01(b * ca) * 255.0f + 0.5f);
    return (ai << 24) | (ri << 16) | (gi << 8) | bi;
}

static HICON create_artery_icon(int size) {
    if (size <= 0 || size > 64) { return NULL; }
    BITMAPINFO bi = {
        .bmiHeader = {
            .biSize = sizeof(BITMAPINFOHEADER),
            .biWidth = size,
            .biHeight = -size,
            .biPlanes = 1,
            .biBitCount = 32,
            .biCompression = BI_RGB
        }
    };
    void *bits = NULL;
    HDC screen = GetDC(NULL);
    HBITMAP color_bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, NULL, 0u);
    ReleaseDC(NULL, screen);
    if (!color_bmp || !bits) {
        if (color_bmp) { DeleteObject(color_bmp); }
        return NULL;
    }

    uint32_t *px = (uint32_t *)bits;
    float s = (float)size;
    float c = (s - 1.0f) * 0.5f;
    float half = s * 0.5f - 0.5f;
    float radius = s * 0.22f;
    float dot_r = s * 0.17f;
    float ring_r = s * 0.30f;
    float glow_r = s * 0.44f;

    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            float dx = (float)x - c;
            float dy = (float)y - c;
            float sd_box = rounded_rect_sdf(dx, dy, half, half, radius);
            float alpha = clamp01(0.5f - sd_box);
            if (alpha <= 0.0f) {
                px[y * size + x] = 0u;
                continue;
            }
            /* Base obsidian #0f1216 + 1px border #272a31 */
            float r = 15.0f / 255.0f, g = 18.0f / 255.0f, b = 22.0f / 255.0f;
            float border = clamp01(1.0f - fabsf(sd_box + 0.55f));
            blend_over(&r, &g, &b, 39.0f / 255.0f, 42.0f / 255.0f, 49.0f / 255.0f, border * 0.95f);
            /* Crimson pulse glow, ring, and core #ff4057 */
            float dist = sqrtf(dx * dx + dy * dy);
            float glow_t = clamp01(1.0f - (dist - dot_r * 0.6f) / (glow_r - dot_r * 0.6f));
            blend_over(&r, &g, &b, 1.0f, 64.0f / 255.0f, 87.0f / 255.0f, glow_t * glow_t * 0.28f);
            float ring_a = clamp01(0.85f - fabsf(dist - ring_r));
            blend_over(&r, &g, &b, 1.0f, 64.0f / 255.0f, 87.0f / 255.0f, ring_a * 0.55f);
            float dot_a = clamp01(0.55f - (dist - dot_r));
            blend_over(&r, &g, &b, 1.0f, 64.0f / 255.0f, 87.0f / 255.0f, dot_a);
            px[y * size + x] = pack_premul_bgra(r, g, b, alpha);
        }
    }

    uint8_t mask_bits[512] = { 0 };
    HBITMAP mask_bmp = CreateBitmap(size, size, 1u, 1u, mask_bits);
    if (!mask_bmp) {
        DeleteObject(color_bmp);
        return NULL;
    }
    ICONINFO ii = { .fIcon = TRUE, .hbmMask = mask_bmp, .hbmColor = color_bmp };
    HICON icon = CreateIconIndirect(&ii);
    DeleteObject(mask_bmp);
    DeleteObject(color_bmp);
    return icon;
}

static HICON try_load_icon_file(const WCHAR *path, int cx, int cy) {
    return (HICON)LoadImageW(NULL, path, IMAGE_ICON, cx, cy,
                             LR_LOADFROMFILE | LR_DEFAULTCOLOR);
}

static HICON load_artery_icon(int cx, int cy) {
    static const WCHAR *const k_candidates[] = {
        L"assets\\brand\\artery.ico",
        L"dist\\assets\\brand\\artery.ico"
    };
    for (size_t i = 0u; i < sizeof(k_candidates) / sizeof(k_candidates[0]); i++) {
        HICON icon = try_load_icon_file(k_candidates[i], cx, cy);
        if (icon) { return icon; }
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
        static const WCHAR k_rel[] = L"assets\\brand\\artery.ico";
        size_t rel_n = sizeof(k_rel) / sizeof(WCHAR);
        if (sep && (size_t)(sep - exe_path) + rel_n <= 1024u) {
            memcpy(sep, k_rel, rel_n * sizeof(WCHAR));
            HICON icon = try_load_icon_file(exe_path, cx, cy);
            if (icon) { return icon; }
        }
    }
    HICON res_icon = (HICON)LoadImageW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(1),
                                       IMAGE_ICON, cx, cy, LR_DEFAULTCOLOR);
    if (res_icon) { return res_icon; }
    return create_artery_icon(cx > cy ? cx : cy);
}

void artery_wv2_destroy_icons(void) {
    if (g_icon_big) { (void)DestroyIcon(g_icon_big); g_icon_big = NULL; }
    if (g_icon_small) { (void)DestroyIcon(g_icon_small); g_icon_small = NULL; }
}

static void apply_icon(HWND hwnd, WPARAM slot, int cx, int cy, HICON *store) {
    HICON next = load_artery_icon(cx, cy);
    if (!next) { return; }
    (void)SendMessageW(hwnd, WM_SETICON, slot, (LPARAM)next);
    if (*store) { (void)DestroyIcon(*store); }
    *store = next;
}

void artery_wv2_style_window_dark(uint64_t hwnd_u64) {
    HWND hwnd = (HWND)(uintptr_t)hwnd_u64;
    if (!hwnd || !IsWindow(hwnd)) { return; }
    LONG_PTR st = GetWindowLongPtrW(hwnd, GWL_STYLE);
    if ((st & WS_CLIPCHILDREN) == 0) {
        (void)SetWindowLongPtrW(hwnd, GWL_STYLE, st | WS_CLIPCHILDREN);
    }
    HMODULE dwm = LoadLibraryW(L"dwmapi.dll");
    if (dwm) {
        ArteryDwmSetAttrFn set_attr = (ArteryDwmSetAttrFn)(void *)GetProcAddress(
            dwm, "DwmSetWindowAttribute");
        if (set_attr) {
            BOOL dark = TRUE;
            COLORREF border = 0x00252323u;  /* #232325 BGR */
            COLORREF caption = 0x000D0C0Cu; /* #0c0c0d BGR */
            COLORREF text = 0x00DDE1E3u;    /* #e3e1dd BGR */
            (void)set_attr(hwnd, ARTERY_DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark));
            (void)set_attr(hwnd, ARTERY_DWMWA_BORDER_COLOR, &border, sizeof(border));
            (void)set_attr(hwnd, ARTERY_DWMWA_CAPTION_COLOR, &caption, sizeof(caption));
            (void)set_attr(hwnd, ARTERY_DWMWA_TEXT_COLOR, &text, sizeof(text));
        }
        (void)FreeLibrary(dwm);
    }
    int big_x = GetSystemMetrics(SM_CXICON);
    int big_y = GetSystemMetrics(SM_CYICON);
    int sm_x = GetSystemMetrics(SM_CXSMICON);
    int sm_y = GetSystemMetrics(SM_CYSMICON);
    apply_icon(hwnd, ICON_BIG, big_x > 0 ? big_x : 32, big_y > 0 ? big_y : 32, &g_icon_big);
    apply_icon(hwnd, ICON_SMALL, sm_x > 0 ? sm_x : 16, sm_y > 0 ? sm_y : 16, &g_icon_small);
}

void artery_wv2_focus_host(uint64_t hwnd_u64) {
    HWND hwnd = (HWND)(uintptr_t)hwnd_u64;
    if (hwnd && IsWindow(hwnd)) { (void)SetFocus(hwnd); }
}

void artery_wv2_park_offscreen(uint64_t hwnd_u64) {
    HWND hwnd = (HWND)(uintptr_t)hwnd_u64;
    if (!hwnd || !IsWindow(hwnd)) { return; }
    LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    (void)SetWindowLongPtrW(hwnd, GWL_EXSTYLE, (ex & ~WS_EX_TOPMOST) | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW);
    (void)SetWindowPos(hwnd, HWND_BOTTOM, -8000, -8000, 1280, 820, SWP_NOACTIVATE | SWP_FRAMECHANGED);
}

uint32_t artery_wv2_prefers_reduced_motion(void) {
    BOOL client_anim = TRUE;
    if (SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0u, &client_anim, 0u)) {
        return client_anim ? 0u : 1u;
    }
    return 0u;
}
