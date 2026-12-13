#ifndef XBOX_UWP_HOST_ENTRY_H
#define XBOX_UWP_HOST_ENTRY_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Runs the UWP AppContainer startup sequence:
 *   1. Resolves LocalState (using override_local_state if non-NULL/non-empty).
 *   2. Optionally redirects stdout/stderr in append mode when log_filename is non-NULL.
 *   3. Reassembles any *.part1..N chunked uploads in LocalState.
 *   4. Loads env_filename (e.g. L"recomp-env.txt") with {LocalState} expansion.
 *   5. Loads title_dll (e.g. L"ts2.dll" or L"tsfp.dll") via uwp_title_load().
 *   6. Invokes recomp_title_main(argc, argv) and unloads the title DLL.
 *
 * Returns the title exit code, or -1 on bootstrap/load failure.
 */
int uwp_host_run_title(const wchar_t *override_local_state,
                       const wchar_t *log_filename,
                       const wchar_t *env_filename,
                       const wchar_t *title_dll,
                       int argc, char **argv);

#ifdef __cplusplus
}
#endif

#endif /* XBOX_UWP_HOST_ENTRY_H */
