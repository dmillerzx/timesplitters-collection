#include "uwp_host_entry.h"
#include "uwp_split_title.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#define TEST_CHECK(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "TEST_CHECK failed at line %d: %s\n", __LINE__, #cond); \
        return 1; \
    } \
} while (0)

static uint32_t g_test_var = 0;
static void (*g_test_fn)(void) = NULL;

int main(void)
{
    wchar_t tmp_root[MAX_PATH];
    wchar_t work_dir[MAX_PATH];
    wchar_t path[MAX_PATH];
    FILE *f;
    const char *v;
    int rc;

    TEST_CHECK(GetTempPathW(MAX_PATH, tmp_root) > 0);
    swprintf(work_dir, MAX_PATH, L"%ls\\uwp_host_test_%lu", tmp_root, GetCurrentProcessId());
    CreateDirectoryW(work_dir, NULL);

    swprintf(path, MAX_PATH, L"%ls\\recomp-env.txt", work_dir);
    f = _wfopen(path, L"wb");
    TEST_CHECK(f != NULL);
    fprintf(f, "RECOMP_WIDESCREEN=1\nRECOMP_SAVE_DIR={LocalState}\\saves\n");
    fclose(f);

    uwp_hle_split_note("hle_var_test", &g_test_var, 1);
    uwp_hle_split_note("hle_fn_test", &g_test_fn, 0);

    rc = uwp_host_run_title(work_dir, NULL, L"recomp-env.txt", L"dummy_title.dll", 0, NULL);
    TEST_CHECK(rc == 42);
    TEST_CHECK(g_test_var == 0x4553000Au);
    TEST_CHECK(g_test_fn != NULL);

    v = getenv("RECOMP_WIDESCREEN");
    TEST_CHECK(v && strcmp(v, "1") == 0);
    v = getenv("RECOMP_SAVE_DIR");
    TEST_CHECK(v && strstr(v, "\\saves") != NULL);

    DeleteFileW(path);
    RemoveDirectoryW(work_dir);
    printf("uwp_host_entry_test: all assertions passed.\n");
    return 0;
}
