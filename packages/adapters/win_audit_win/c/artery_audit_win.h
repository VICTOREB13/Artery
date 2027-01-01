#pragma once

#include <windows.h>
#include <stdint.h>

WCHAR *artery_audit_utf8_to_wide(const uint8_t *utf8, uint64_t len);
void artery_audit_free_wide(WCHAR *wstr);
uint32_t artery_audit_collect_pids(uint32_t root_pid, uint32_t *out_pids, uint32_t cap);
int artery_audit_pid_in_list(uint32_t pid, const uint32_t *pids, uint32_t count);

uint32_t artery_audit_win_launch(
    const uint8_t *exe, uint64_t exe_len,
    const uint8_t *cmd, uint64_t cmd_len,
    const uint8_t *workdir, uint64_t workdir_len,
    const uint8_t *localappdata, uint64_t localappdata_len);
uint64_t artery_audit_win_find_window(uint32_t root_pid, uint32_t timeout_ms);
void artery_audit_win_close_process(uint32_t root_pid, uint64_t hwnd_u64);
int32_t artery_audit_win_sample_tree(
    uint32_t root_pid,
    uint64_t *out_ws,
    uint64_t *out_priv,
    uint64_t *out_cpu_100ns);
void artery_audit_win_remove_dir(const uint8_t *dir, uint64_t dir_len);

void artery_audit_win_enable_dpi(void);
int32_t artery_audit_win_client_geom(
    uint64_t hwnd_u64,
    int32_t *out_sx,
    int32_t *out_sy,
    int32_t *out_cw,
    int32_t *out_ch,
    uint32_t *out_dpi);
uint32_t artery_audit_win_is_occluded(uint64_t hwnd_u64, uint32_t root_pid);
int32_t artery_audit_win_capture_rgb(
    uint64_t hwnd_u64,
    uint32_t composite_owned,
    uint8_t *out_rgb,
    uint64_t cap_bytes,
    uint32_t *out_w,
    uint32_t *out_h);
void artery_audit_win_click_logical(uint64_t hwnd_u64, float lx, float ly);
void artery_audit_win_press_key(uint64_t hwnd_u64, uint8_t vk, uint32_t with_ctrl);
void artery_audit_win_post_wheel(uint64_t hwnd_u64, int32_t sx, int32_t sy, int32_t delta);
