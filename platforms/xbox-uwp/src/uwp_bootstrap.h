#ifndef XBOX_UWP_BOOTSTRAP_H
#define XBOX_UWP_BOOTSTRAP_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Resolves the UWP LocalState directory from GetTempPathW (<pkg>\AC\Temp\ -> <pkg>\LocalState\).
 * Returns 1 on success, 0 on failure. Always NUL-terminates out_dir if cap > 0. */
int uwp_resolve_local_state(wchar_t *out_dir, size_t cap);

/* Redirects stdout and stderr to <local_state_dir>\<filename> in append mode ("a")
 * so both streams share the file without clobbering each other's offsets.
 * Returns 1 on success, 0 on failure. */
int uwp_redirect_logs(const wchar_t *local_state_dir, const wchar_t *filename);

/* Reads KEY=VALUE lines (skipping blank lines and '#' comments) from
 * <local_state_dir>\<filename> and populates the CRT environment via _putenv_s.
 * Returns the number of variables applied, or -1 if the file does not exist. */
int uwp_load_env_file(const wchar_t *local_state_dir, const wchar_t *filename);

/* Scans <dir> for "<name>.part1" chunked uploads (used to work around Xbox Device Portal's
 * ~900 MiB upload limit), reassembles sequential .part1..partN chunks into "<name>",
 * and removes the chunk files after atomic rename.
 * Returns the number of files reassembled, or -1 on error. */
int uwp_reassemble_split_files(const wchar_t *dir);

#ifdef __cplusplus
}
#endif

#endif /* XBOX_UWP_BOOTSTRAP_H */
