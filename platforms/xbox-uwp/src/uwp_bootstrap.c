#include "uwp_bootstrap.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

static int ensure_trailing_slash(wchar_t *buf, size_t cap)
{
    size_t len = wcslen(buf);
    if (len == 0)
        return 0;
    if (buf[len - 1] != L'\\' && buf[len - 1] != L'/') {
        if (len + 1 >= cap)
            return 0;
        buf[len] = L'\\';
        buf[len + 1] = L'\0';
    }
    return 1;
}

int uwp_resolve_local_state(wchar_t *out_dir, size_t cap)
{
    wchar_t tmp[MAX_PATH];
    DWORD n;
    size_t len;
    int levels = 0;

    if (!out_dir || cap == 0)
        return 0;
    out_dir[0] = L'\0';

    n = GetTempPathW(MAX_PATH, tmp);
    if (n == 0 || n >= MAX_PATH)
        return 0;

    /* Strip trailing separator(s) */
    len = (size_t)n;
    while (len > 0 && (tmp[len - 1] == L'\\' || tmp[len - 1] == L'/'))
        tmp[--len] = L'\0';

    /* Walk up two levels: <pkg>\AC\Temp -> <pkg> */
    while (len > 0 && levels < 2) {
        if (tmp[len - 1] == L'\\' || tmp[len - 1] == L'/')
            levels++;
        len--;
    }
    if (levels < 2)
        return 0;

    tmp[len + 1] = L'\0';
    if (wcslen(tmp) + wcslen(L"\\LocalState\\") + 1 > cap)
        return 0;

    wcscpy(out_dir, tmp);
    wcscat(out_dir, L"\\LocalState\\");
    return 1;
}

int uwp_redirect_logs(const wchar_t *local_state_dir, const wchar_t *filename)
{
    wchar_t path[MAX_PATH];
    FILE *f_out;
    FILE *f_err;

    if (!local_state_dir || !filename || !*filename)
        return 0;
    if (wcslen(local_state_dir) + wcslen(filename) + 2 > MAX_PATH)
        return 0;

    wcscpy(path, local_state_dir);
    if (!ensure_trailing_slash(path, MAX_PATH))
        return 0;
    wcscat(path, filename);

    /* Open both streams in append mode ("a") so stdout and stderr do not overwrite each other. */
    f_out = _wfreopen(path, L"a", stdout);
    f_err = _wfreopen(path, L"a", stderr);
    if (!f_out || !f_err)
        return 0;

    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);
    return 1;
}

static char *trim_ascii(char *s)
{
    size_t len;
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n')
        s++;
    len = strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' || s[len - 1] == '\r' || s[len - 1] == '\n'))
        s[--len] = '\0';
    return s;
}

static int expand_local_state_token(const wchar_t *local_state_dir, const char *val,
                                    char *out, size_t cap)
{
    const char *tok = "{LocalState}";
    size_t tok_len = 12;
    char ls_utf8[MAX_PATH * 3];
    int n;
    size_t ls_len;
    const char *p = val;
    size_t pos = 0;

    if (!strstr(val, tok)) {
        if (strlen(val) >= cap)
            return 0;
        strcpy(out, val);
        return 1;
    }

    n = WideCharToMultiByte(CP_UTF8, 0, local_state_dir, -1, ls_utf8, sizeof(ls_utf8), NULL, NULL);
    if (n <= 1)
        return 0;
    ls_len = (size_t)(n - 1);
    while (ls_len > 0 && (ls_utf8[ls_len - 1] == '\\' || ls_utf8[ls_len - 1] == '/'))
        ls_utf8[--ls_len] = '\0';

    while (*p) {
        if (strncmp(p, tok, tok_len) == 0) {
            if (pos + ls_len >= cap)
                return 0;
            memcpy(out + pos, ls_utf8, ls_len);
            pos += ls_len;
            p += tok_len;
        } else {
            if (pos + 1 >= cap)
                return 0;
            out[pos++] = *p++;
        }
    }
    out[pos] = '\0';
    return 1;
}

int uwp_load_env_file(const wchar_t *local_state_dir, const wchar_t *filename)
{
    wchar_t path[MAX_PATH];
    FILE *f;
    char line[1024];
    char expanded[2048];
    int applied = 0;

    if (!local_state_dir || !filename || !*filename)
        return -1;
    if (wcslen(local_state_dir) + wcslen(filename) + 2 > MAX_PATH)
        return -1;

    wcscpy(path, local_state_dir);
    if (!ensure_trailing_slash(path, MAX_PATH))
        return -1;
    wcscat(path, filename);

    f = _wfopen(path, L"r");
    if (!f)
        return -1;

    while (fgets(line, sizeof(line), f)) {
        char *eq;
        char *key;
        char *val;
        char *trimmed = trim_ascii(line);
        if (!*trimmed || *trimmed == '#')
            continue;
        eq = strchr(trimmed, '=');
        if (!eq)
            continue;
        *eq = '\0';
        key = trim_ascii(trimmed);
        val = trim_ascii(eq + 1);
        if (!*key)
            continue;
        if (!expand_local_state_token(local_state_dir, val, expanded, sizeof(expanded)))
            continue;
        if (_putenv_s(key, expanded) == 0)
            applied++;
    }

    fclose(f);
    return applied;
}

static int copy_stream_chunk(FILE *dst, const wchar_t *chunk_path)
{
    FILE *src = _wfopen(chunk_path, L"rb");
    char buf[65536];
    size_t n;

    if (!src)
        return 0;

    while ((n = fread(buf, 1, sizeof(buf), src)) > 0) {
        if (fwrite(buf, 1, n, dst) != n) {
            fclose(src);
            return 0;
        }
    }
    if (ferror(src)) {
        fclose(src);
        return 0;
    }
    fclose(src);
    return 1;
}

int uwp_reassemble_split_files(const wchar_t *dir)
{
    wchar_t base_dir[MAX_PATH];
    wchar_t pattern[MAX_PATH];
    WIN32_FIND_DATAW fd;
    HANDLE h;
    int reassembled = 0;

    if (!dir || !*dir)
        return -1;
    if (wcslen(dir) + 10 >= MAX_PATH)
        return -1;

    wcscpy(base_dir, dir);
    if (!ensure_trailing_slash(base_dir, MAX_PATH))
        return -1;

    wcscpy(pattern, base_dir);
    wcscat(pattern, L"*.part1");

    h = FindFirstFileW(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) {
        DWORD err = GetLastError();
        return (err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND) ? 0 : -1;
    }

    do {
        wchar_t base_name[MAX_PATH];
        wchar_t out_path[MAX_PATH];
        wchar_t tmp_path[MAX_PATH];
        size_t name_len;
        FILE *dst;
        int part = 1;
        int ok = 1;

        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            continue;

        name_len = wcslen(fd.cFileName);
        if (name_len <= 6) /* ".part1" */
            continue;

        wcsncpy(base_name, fd.cFileName, name_len - 6);
        base_name[name_len - 6] = L'\0';

        if (wcslen(base_dir) + wcslen(base_name) + 16 >= MAX_PATH) {
            FindClose(h);
            return -1;
        }

        swprintf(out_path, MAX_PATH, L"%ls%ls", base_dir, base_name);
        swprintf(tmp_path, MAX_PATH, L"%ls%ls.tmp", base_dir, base_name);

        dst = _wfopen(tmp_path, L"wb");
        if (!dst) {
            FindClose(h);
            return -1;
        }

        for (;;) {
            wchar_t part_path[MAX_PATH];
            DWORD attrs;
            swprintf(part_path, MAX_PATH, L"%ls%ls.part%d", base_dir, base_name, part);
            attrs = GetFileAttributesW(part_path);
            if (attrs == INVALID_FILE_ATTRIBUTES)
                break;
            if (!copy_stream_chunk(dst, part_path)) {
                ok = 0;
                break;
            }
            part++;
        }

        if (fclose(dst) != 0)
            ok = 0;

        if (!ok || part == 1) {
            DeleteFileW(tmp_path);
            FindClose(h);
            return -1;
        }

        if (!MoveFileExW(tmp_path, out_path, MOVEFILE_REPLACE_EXISTING)) {
            DeleteFileW(tmp_path);
            FindClose(h);
            return -1;
        }

        for (int i = 1; i < part; i++) {
            wchar_t part_path[MAX_PATH];
            swprintf(part_path, MAX_PATH, L"%ls%ls.part%d", base_dir, base_name, i);
            DeleteFileW(part_path);
        }
        reassembled++;
    } while (FindNextFileW(h, &fd));

    FindClose(h);
    return reassembled;
}
