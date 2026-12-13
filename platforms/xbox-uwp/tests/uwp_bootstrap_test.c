#include "uwp_bootstrap.h"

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

static int write_text_file(const wchar_t *path, const char *text)
{
    FILE *f = _wfopen(path, L"wb");
    size_t len = strlen(text);
    if (!f)
        return 0;
    fwrite(text, 1, len, f);
    fclose(f);
    return 1;
}

static int read_text_file(const wchar_t *path, char *buf, size_t cap)
{
    FILE *f = _wfopen(path, L"rb");
    size_t n;
    if (!f)
        return 0;
    n = fread(buf, 1, cap - 1, f);
    buf[n] = '\0';
    fclose(f);
    return 1;
}

int main(void)
{
    wchar_t tmp_root[MAX_PATH];
    wchar_t work_dir[MAX_PATH];
    wchar_t path[MAX_PATH];
    char buf[512];
    const char *env_val;
    int count;

    TEST_CHECK(GetTempPathW(MAX_PATH, tmp_root) > 0);
    swprintf(work_dir, MAX_PATH, L"%ls\\uwp_bootstrap_test_%lu", tmp_root, GetCurrentProcessId());
    CreateDirectoryW(work_dir, NULL);

    /* 1. Test uwp_load_env_file (including {LocalState} token expansion) */
    swprintf(path, MAX_PATH, L"%ls\\recomp-env.txt", work_dir);
    TEST_CHECK(write_text_file(path,
        "# Comment line\r\n"
        "\r\n"
        "RECOMP_WIDESCREEN=1\r\n"
        "  RECOMP_RES_SCALE = 2  \r\n"
        "RECOMP_SAVE_DIR={LocalState}\\saves\r\n"
        "RECOMP_XLINK_SAFE=0\n"));

    count = uwp_load_env_file(work_dir, L"recomp-env.txt");
    TEST_CHECK(count == 4);

    env_val = getenv("RECOMP_WIDESCREEN");
    TEST_CHECK(env_val && strcmp(env_val, "1") == 0);
    env_val = getenv("RECOMP_RES_SCALE");
    TEST_CHECK(env_val && strcmp(env_val, "2") == 0);
    env_val = getenv("RECOMP_SAVE_DIR");
    TEST_CHECK(env_val && strstr(env_val, "\\saves") != NULL && strstr(env_val, "{LocalState}") == NULL);
    env_val = getenv("RECOMP_XLINK_SAFE");
    TEST_CHECK(env_val && strcmp(env_val, "0") == 0);

    /* 2. Test uwp_reassemble_split_files */
    swprintf(path, MAX_PATH, L"%ls\\game.bin.part1", work_dir);
    TEST_CHECK(write_text_file(path, "HELLO_"));
    swprintf(path, MAX_PATH, L"%ls\\game.bin.part2", work_dir);
    TEST_CHECK(write_text_file(path, "XBOX_"));
    swprintf(path, MAX_PATH, L"%ls\\game.bin.part3", work_dir);
    TEST_CHECK(write_text_file(path, "UWP!"));

    count = uwp_reassemble_split_files(work_dir);
    TEST_CHECK(count == 1);

    swprintf(path, MAX_PATH, L"%ls\\game.bin", work_dir);
    TEST_CHECK(read_text_file(path, buf, sizeof(buf)));
    TEST_CHECK(strcmp(buf, "HELLO_XBOX_UWP!") == 0);

    /* Chunks must be cleaned up after reassembly */
    swprintf(path, MAX_PATH, L"%ls\\game.bin.part1", work_dir);
    TEST_CHECK(GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES);

    /* 3. Test uwp_redirect_logs (append mode preserves both streams) */
    TEST_CHECK(uwp_redirect_logs(work_dir, L"boot.log") == 1);
    fprintf(stdout, "OUT_LINE\n");
    fprintf(stderr, "ERR_LINE\n");
    fflush(stdout);
    fflush(stderr);

    /* Cleanup temp artifacts */
    swprintf(path, MAX_PATH, L"%ls\\boot.log", work_dir);
    TEST_CHECK(read_text_file(path, buf, sizeof(buf)));
    TEST_CHECK(strstr(buf, "OUT_LINE") != NULL);
    TEST_CHECK(strstr(buf, "ERR_LINE") != NULL);

    /* Reopen NUL so we can delete boot.log cleanly on Windows */
    freopen("NUL", "w", stdout);
    freopen("NUL", "w", stderr);

    swprintf(path, MAX_PATH, L"%ls\\recomp-env.txt", work_dir);
    DeleteFileW(path);
    swprintf(path, MAX_PATH, L"%ls\\game.bin", work_dir);
    DeleteFileW(path);
    swprintf(path, MAX_PATH, L"%ls\\boot.log", work_dir);
    DeleteFileW(path);
    RemoveDirectoryW(work_dir);

    return 0;
}
