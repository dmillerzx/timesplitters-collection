#include "uwp_host_entry.h"
#include "uwp_bootstrap.h"
#include "uwp_split_title.h"

#include <stdio.h>
#include <wchar.h>

int uwp_host_run_title(const wchar_t *override_local_state,
                       const wchar_t *log_filename,
                       const wchar_t *env_filename,
                       const wchar_t *title_dll,
                       int argc, char **argv)
{
    wchar_t local_state[512];
    uwp_title_main_fn entry;
    int rc;

    if (!title_dll || !*title_dll)
        return -1;

    if (override_local_state && *override_local_state) {
        wcsncpy(local_state, override_local_state, sizeof(local_state) / sizeof(local_state[0]) - 1);
        local_state[sizeof(local_state) / sizeof(local_state[0]) - 1] = L'\0';
    } else if (!uwp_resolve_local_state(local_state, sizeof(local_state) / sizeof(local_state[0]))) {
        fprintf(stderr, "[UWP-HOST] failed to resolve LocalState directory\n");
        return -1;
    }

    if (log_filename && *log_filename)
        uwp_redirect_logs(local_state, log_filename);

    uwp_reassemble_split_files(local_state);

    if (env_filename && *env_filename)
        uwp_load_env_file(local_state, env_filename);

    entry = uwp_title_load(title_dll);
    if (!entry) {
        fprintf(stderr, "[UWP-HOST] failed to load title DLL %ls\n", title_dll);
        return -1;
    }

    rc = entry(argc, argv);
    uwp_title_unload();
    return rc;
}
