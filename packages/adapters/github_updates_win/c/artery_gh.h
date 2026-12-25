#ifndef ARTERY_GH_H
#define ARTERY_GH_H

#include <windows.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Public C23 FFI surface exported for Blood `extern service`. */
int32_t artery_gh_get_latest(
    const uint8_t *owner, uint64_t owner_len,
    const uint8_t *repo, uint64_t repo_len,
    const uint8_t *token, uint64_t token_len,
    uint8_t *out_buf, uint64_t out_cap,
    uint64_t *out_len,
    int32_t *out_status);

int32_t artery_gh_download_file(
    const uint8_t *url, uint64_t url_len,
    const uint8_t *token, uint64_t token_len,
    const uint8_t *dest_path, uint64_t dest_len,
    int32_t *out_status);

int32_t artery_gh_sha256_file(
    const uint8_t *file_path, uint64_t path_len,
    uint8_t *out_hex, uint64_t out_cap);

int32_t artery_gh_read_text_file(
    const uint8_t *file_path, uint64_t path_len,
    uint8_t *out_buf, uint64_t out_cap,
    uint64_t *out_len);

int32_t artery_gh_launch_updater(
    const uint8_t *script_path, uint64_t script_len,
    const uint8_t *zip_path, uint64_t zip_len,
    const uint8_t *target_dir, uint64_t target_len,
    uint32_t pid);

uint32_t artery_gh_current_pid(void);

/* Internal shared UTF-8 helpers implemented in `artery_gh_hash.c`. */
WCHAR *artery_gh_utf8_to_wide(const uint8_t *utf8, uint64_t len);
void   artery_gh_free_wide(WCHAR *wstr);

#ifdef __cplusplus
}
#endif

#endif /* ARTERY_GH_H */
