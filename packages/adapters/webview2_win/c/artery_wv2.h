#ifndef ARTERY_WV2_H
#define ARTERY_WV2_H

#include <windows.h>
#include <objbase.h>
#include <stdint.h>
#include "WebView2.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Event kinds pushed to the FIFO ring buffer. */
enum ArteryWv2EventKind {
    ARTERY_WV2_EVT_URL_CHANGED     = 1u,
    ARTERY_WV2_EVT_TITLE_CHANGED   = 2u,
    ARTERY_WV2_EVT_LOAD_STARTED    = 3u,
    ARTERY_WV2_EVT_LOAD_FINISHED   = 4u, /* flag = ok ? 1 : 0 */
    ARTERY_WV2_EVT_HISTORY_CHANGED = 5u, /* flag = (back ? 1 : 0) | (fwd ? 2 : 0) */
    ARTERY_WV2_EVT_INIT_FAILED     = 6u, /* flag = (uint32_t)HRESULT */
    ARTERY_WV2_EVT_READY           = 7u
};

/* Public C23 FFI surface exported for Blood `extern service`. */
uint64_t artery_wv2_find_host_hwnd(const uint8_t *title_utf8, uint64_t title_len);
int32_t  artery_wv2_init(uint64_t parent_hwnd_u64,
                         const uint8_t *user_data_utf8,
                         uint64_t user_data_len);
int32_t  artery_wv2_last_hr(void);
uint32_t artery_wv2_poll_event(uint32_t *kind_out,
                               uint32_t *flag_out,
                               uint8_t *text_buf,
                               uint64_t text_cap,
                               uint64_t *text_len_out);
int32_t  artery_wv2_navigate(const uint8_t *url_utf8, uint64_t url_len);
void     artery_wv2_go_back(void);
void     artery_wv2_go_forward(void);
void     artery_wv2_reload(void);
void     artery_wv2_set_bounds(int32_t x, int32_t y, int32_t w, int32_t h);
void     artery_wv2_set_visible(uint32_t visible);
void     artery_wv2_style_window_dark(uint64_t hwnd_u64);
void     artery_wv2_focus_host(uint64_t hwnd_u64);
void     artery_wv2_shutdown(void);

/* Internal shared definitions between artery_wv2.c and artery_wv2_com.c. */
#define ARTERY_WV2_QUEUE_CAP    64u
#define ARTERY_WV2_TEXT_MAX     2048u
#define ARTERY_WV2_PENDING_MAX  4096u
#define ARTERY_WV2_CLASS_NAME   L"ArteryWv2Container"

typedef HRESULT (STDAPICALLTYPE *ArteryCreateEnvFn)(
    PCWSTR browserExecutableFolder,
    PCWSTR userDataFolder,
    ICoreWebView2EnvironmentOptions *environmentOptions,
    ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *environmentCreatedHandler);

typedef struct ArteryWv2EventSlot {
    uint32_t kind;
    uint32_t flag;
    uint32_t text_len;
    uint8_t  text[ARTERY_WV2_TEXT_MAX];
} ArteryWv2EventSlot;

typedef struct ArteryWv2State {
    HMODULE                   loader_mod;
    ArteryCreateEnvFn         create_env_fn;
    HWND                      parent_hwnd;
    HWND                      child_hwnd;
    BOOL                      class_registered;
    ICoreWebView2Environment *env;
    ICoreWebView2Controller  *controller;
    ICoreWebView2            *webview;
    HRESULT                   last_hr;
    uint32_t                  generation;
    uint32_t                  init_pending;
    uint32_t                  shutting_down;
    int32_t                   bounds_x;
    int32_t                   bounds_y;
    int32_t                   bounds_w;
    int32_t                   bounds_h;
    uint32_t                  visible;
    uint32_t                  has_pending_url;
    uint64_t                  pending_url_len;
    uint8_t                   pending_url[ARTERY_WV2_PENDING_MAX];
    EventRegistrationToken    tok_nav_starting;
    EventRegistrationToken    tok_nav_completed;
    EventRegistrationToken    tok_source_changed;
    EventRegistrationToken    tok_title_changed;
    EventRegistrationToken    tok_history_changed;
    uint32_t                  has_tok_nav_starting;
    uint32_t                  has_tok_nav_completed;
    uint32_t                  has_tok_source_changed;
    uint32_t                  has_tok_title_changed;
    uint32_t                  has_tok_history_changed;
    SRWLOCK                   evt_lock;
    uint32_t                  evt_head;
    uint32_t                  evt_tail;
    uint32_t                  evt_count;
    ArteryWv2EventSlot        evt_ring[ARTERY_WV2_QUEUE_CAP];
} ArteryWv2State;

extern ArteryWv2State g_wv2;

void     artery_wv2_push_event(uint32_t kind,
                               uint32_t flag,
                               const uint8_t *text,
                               uint64_t text_len);
void     artery_wv2_push_wide_event(uint32_t kind, uint32_t flag, PCWSTR wtext);
void     artery_wv2_push_init_failed(HRESULT hr, const char *stage);
WCHAR   *artery_wv2_utf8_to_wide(const uint8_t *utf8, uint64_t len);
void     artery_wv2_free_wide(WCHAR *wstr);
void     artery_wv2_apply_bounds_and_visibility(void);
void     artery_wv2_flush_pending_url(void);

HRESULT  artery_wv2_ensure_loader(void);
HRESULT  artery_wv2_com_start_env(PCWSTR user_data_folder, uint32_t gen);
void     artery_wv2_com_remove_handlers(ICoreWebView2 *webview);
void     artery_wv2_destroy_icons(void);

#ifdef __cplusplus
}
#endif

#endif /* ARTERY_WV2_H */
