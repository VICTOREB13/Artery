#ifndef ARTERY_CEF_H
#define ARTERY_CEF_H

#include <windows.h>
#include <stdint.h>
#include <stddef.h>

#include "include/cef_api_hash.h"
#include "include/capi/cef_app_capi.h"
#include "include/capi/cef_browser_capi.h"
#include "include/capi/cef_client_capi.h"
#include "include/capi/cef_command_line_capi.h"
#include "include/capi/cef_display_handler_capi.h"
#include "include/capi/cef_frame_capi.h"
#include "include/capi/cef_keyboard_handler_capi.h"
#include "include/capi/cef_life_span_handler_capi.h"
#include "include/capi/cef_load_handler_capi.h"
#include "include/capi/cef_request_capi.h"
#include "include/capi/cef_request_handler_capi.h"
#include "include/capi/cef_resource_request_handler_capi.h"

#ifdef __cplusplus
extern "C" {
#endif

// Event kinds matching `artery.core.EngineEvent` and `artery_wv2`.
enum ArteryCefEventKind {
    ARTERY_CEF_EVT_URL_CHANGED     = 1u,
    ARTERY_CEF_EVT_TITLE_CHANGED   = 2u,
    ARTERY_CEF_EVT_LOAD_STARTED    = 3u,
    ARTERY_CEF_EVT_LOAD_FINISHED   = 4u,
    ARTERY_CEF_EVT_HISTORY_CHANGED = 5u,
    ARTERY_CEF_EVT_INIT_FAILED     = 6u,
    ARTERY_CEF_EVT_READY           = 7u,
    ARTERY_CEF_EVT_ACCELERATOR     = 8u
};

#define ARTERY_CEF_MOD_CTRL     1u
#define ARTERY_CEF_MOD_ALT      2u
#define ARTERY_CEF_MOD_SHIFT    4u

#define ARTERY_CEF_MAX_TABS     16u
#define ARTERY_CEF_QUEUE_CAP    64u
#define ARTERY_CEF_TEXT_MAX     2048u
#define ARTERY_CEF_PENDING_MAX  4096u

// Public C23 FFI surface exported for Blood `extern service`.
uint32_t artery_cef_available(void);
int32_t  artery_cef_init(uint64_t parent_hwnd_u64,
                         const uint8_t *user_data_utf8,
                         uint64_t user_data_len);
void     artery_cef_pump(void);
void     artery_cef_shutdown(void);
void     artery_cef_set_eco_profile(uint32_t eco);
void     artery_cef_trim_memory(void);
uint32_t artery_cef_poll_event(uint32_t *kind_out,
                               uint32_t *flag_out,
                               uint8_t *text_buf,
                               uint64_t text_cap,
                               uint64_t *text_len_out);
int32_t  artery_cef_navigate(const uint8_t *url_utf8, uint64_t url_len);
void     artery_cef_go_back(void);
void     artery_cef_go_forward(void);
void     artery_cef_reload(void);
void     artery_cef_set_bounds(int32_t x, int32_t y, int32_t w, int32_t h);
void     artery_cef_set_visible(uint32_t visible);
void     artery_cef_create_tab(uint64_t tab_id);
void     artery_cef_select_tab(uint64_t tab_id);
void     artery_cef_close_tab(uint64_t tab_id);
void     artery_cef_suspend_tab(uint64_t tab_id);
void     artery_cef_resume_tab(uint64_t tab_id);
void     artery_cef_discard_tab(uint64_t tab_id);
void     artery_cef_set_tracker_blocking(uint32_t enabled);
uint32_t artery_cef_load_blocklist(const uint8_t *data, uint64_t len);
void     artery_cef_set_allowlisted_host(const uint8_t *host_utf8,
                                         uint64_t host_len,
                                         uint32_t allow);
uint32_t artery_cef_blocklist_size(void);
uint64_t artery_cef_blocked_count(void);
int32_t  artery_cef_last_error(void);

// Dynamic `libcef.dll` function pointers (zero link-time libcef.lib dep).
typedef const char *(CEF_EXPORT *CefApiHashFn)(int version, int entry);
typedef int (CEF_EXPORT *CefInitializeFn)(const cef_main_args_t *args,
                                          const cef_settings_t *settings,
                                          cef_app_t *application,
                                          void *windows_sandbox_info);
typedef void (CEF_EXPORT *CefShutdownFn)(void);
typedef void (CEF_EXPORT *CefDoMsgLoopWorkFn)(void);
typedef int (CEF_EXPORT *CefCreateBrowserFn)(const cef_window_info_t *info,
                                             cef_client_t *client,
                                             const cef_string_t *url,
                                             const cef_browser_settings_t *settings,
                                             struct _cef_dictionary_value_t *extra,
                                             struct _cef_request_context_t *ctx);
typedef int (CEF_EXPORT *CefStrUtf8ToUtf16Fn)(const char *src,
                                              size_t src_len,
                                              cef_string_utf16_t *out);
typedef int (CEF_EXPORT *CefStrUtf16ToUtf8Fn)(const char16_t *src,
                                              size_t src_len,
                                              cef_string_utf8_t *out);
typedef void (CEF_EXPORT *CefStrUtf16ClearFn)(cef_string_utf16_t *str);
typedef void (CEF_EXPORT *CefStrUtf8ClearFn)(cef_string_utf8_t *str);
typedef void (CEF_EXPORT *CefStrUserfreeUtf16FreeFn)(cef_string_userfree_utf16_t str);
typedef int (CEF_EXPORT *CefStrUtf16SetFn)(const char16_t *src,
                                           size_t src_len,
                                           cef_string_utf16_t *out,
                                           int copy);

typedef struct ArteryCefFns {
    CefApiHashFn              api_hash;
    CefInitializeFn           initialize;
    CefShutdownFn             shutdown;
    CefDoMsgLoopWorkFn        do_message_loop_work;
    CefCreateBrowserFn        create_browser;
    CefStrUtf8ToUtf16Fn       utf8_to_utf16;
    CefStrUtf16ToUtf8Fn       utf16_to_utf8;
    CefStrUtf16ClearFn        utf16_clear;
    CefStrUtf8ClearFn         utf8_clear;
    CefStrUserfreeUtf16FreeFn userfree_utf16_free;
    CefStrUtf16SetFn          utf16_set;
} ArteryCefFns;

typedef struct ArteryCefEventSlot {
    uint32_t kind;
    uint32_t flag;
    uint32_t text_len;
    uint8_t  text[ARTERY_CEF_TEXT_MAX];
} ArteryCefEventSlot;

typedef struct ArteryCefTab {
    uint32_t       used;
    uint32_t       closing;
    uint32_t       creating;
    uint32_t       suspended;
    uint32_t       gen;
    uint64_t       tab_id;
    int            browser_id;
    HWND           child_hwnd;
    cef_browser_t *browser;
    uint32_t       has_pending_url;
    uint64_t       pending_url_len;
    uint8_t        pending_url[ARTERY_CEF_PENDING_MAX];
} ArteryCefTab;

typedef struct ArteryCefState {
    HMODULE            libcef_mod;
    ArteryCefFns       fn;
    HWND               parent_hwnd;
    uint32_t           initialized;
    uint32_t           shutting_down;
    int32_t            last_error;
    int32_t            bounds_x;
    int32_t            bounds_y;
    int32_t            bounds_w;
    int32_t            bounds_h;
    uint32_t           visible;
    uint32_t           has_active;
    uint32_t           active_slot;
    uint32_t           eco_profile;
    uint32_t           tracker_blocking;
    volatile LONG64    blocked_count;
    ArteryCefTab       tabs[ARTERY_CEF_MAX_TABS];
    SRWLOCK            evt_lock;
    uint32_t           evt_head;
    uint32_t           evt_tail;
    uint32_t           evt_count;
    ArteryCefEventSlot evt_ring[ARTERY_CEF_QUEUE_CAP];
} ArteryCefState;

extern ArteryCefState g_cef;

// Internal helpers across c/artery_cef*.c.
uint32_t artery_cef_detect_dir(WCHAR *out_dir, size_t cap);
void     artery_cef_push_event(uint32_t kind, uint32_t flag,
                               const uint8_t *text, uint64_t text_len);
void     artery_cef_push_cef_str_event(uint32_t kind, uint32_t flag,
                                       const cef_string_t *str);
void     artery_cef_push_init_failed(int32_t code, const char *stage);
void     artery_cef_init_handlers(void);
cef_app_t    *artery_cef_get_app(void);
cef_client_t *artery_cef_get_tab_client(uint32_t slot, uint32_t gen);
void     artery_cef_on_browser_created(uint32_t slot, uint32_t gen,
                                       cef_browser_t *browser);
void     artery_cef_on_browser_closing(uint32_t slot, uint32_t gen,
                                       cef_browser_t *browser);
uint32_t artery_cef_is_active_browser(cef_browser_t *browser);
uint32_t artery_cef_is_blocked_cef_str(const cef_string_t *req_url,
                                       const cef_string_t *page_url);
void     artery_cef_apply_tab_bounds_visibility(ArteryCefTab *tab,
                                                uint32_t is_active);
void     artery_cef_close_all_tabs(void);
uint32_t artery_cef_any_tab_alive(void);

#ifdef __cplusplus
}
#endif

#endif // ARTERY_CEF_H
