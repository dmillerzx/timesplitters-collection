#include "collection_config.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <direct.h>
#define PATH_SEP '\\'
#define MKDIR_ONE(p) _mkdir(p)
#else
#include <sys/stat.h>
#include <unistd.h>
#define PATH_SEP '/'
#define MKDIR_ONE(p) mkdir((p), 0755)
#endif

static void copy_str(char *dst, size_t dst_sz, const char *src)
{
    if (!dst || dst_sz == 0)
        return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    snprintf(dst, dst_sz, "%s", src);
}

static char *trim_ws(char *s)
{
    char *end;
    while (*s && isspace((unsigned char)*s))
        s++;
    if (*s == '\0')
        return s;
    end = s + strlen(s) - 1;
    while (end > s && isspace((unsigned char)*end))
        *end-- = '\0';
    return s;
}

static int is_abs_path(const char *p)
{
    if (!p || !*p)
        return 0;
#ifdef _WIN32
    if (isalpha((unsigned char)p[0]) && p[1] == ':')
        return 1;
    if ((p[0] == '\\' && p[1] == '\\') || (p[0] == '/' && p[1] == '/'))
        return 1;
    return 0;
#else
    return p[0] == '/';
#endif
}

static void join_path(char *out, size_t out_sz, const char *base, const char *rel)
{
    size_t len;
    if (!out || out_sz == 0)
        return;
    if (!base || !*base || is_abs_path(rel)) {
        copy_str(out, out_sz, rel);
        return;
    }
    len = strlen(base);
    if (base[len - 1] == '/' || base[len - 1] == '\\')
        snprintf(out, out_sz, "%s%s", base, rel);
    else
        snprintf(out, out_sz, "%s%c%s", base, PATH_SEP, rel);
}

int collection_file_exists(const char *path)
{
    if (!path || !*path)
        return 0;
#ifdef _WIN32
    {
        DWORD attr = GetFileAttributesA(path);
        return attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY);
    }
#else
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
#endif
}

int collection_dir_exists(const char *path)
{
    if (!path || !*path)
        return 0;
#ifdef _WIN32
    {
        DWORD attr = GetFileAttributesA(path);
        return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY);
    }
#else
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
#endif
}

int collection_exe_dir(char *out, size_t out_sz)
{
    char buf[1024];
    char *slash;
    char *bslash;
    char *sep;

    if (!out || out_sz == 0)
        return 0;
#ifdef _WIN32
    {
        DWORD n = GetModuleFileNameA(NULL, buf, (DWORD)sizeof(buf));
        if (n == 0 || n >= sizeof(buf)) {
            copy_str(out, out_sz, ".");
            return 0;
        }
    }
#else
    {
        ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
        if (n <= 0) {
            copy_str(out, out_sz, ".");
            return 0;
        }
        buf[n] = '\0';
    }
#endif
    slash = strrchr(buf, '/');
    bslash = strrchr(buf, '\\');
    sep = (slash > bslash) ? slash : bslash;
    if (sep)
        *sep = '\0';
    else
        copy_str(buf, sizeof(buf), ".");
    copy_str(out, out_sz, buf);
    return 1;
}

int collection_find_root(const char *exe_dir, char *out, size_t out_sz)
{
    char cur[1024];
    int depth;

    if (!out || out_sz == 0)
        return 0;
    copy_str(cur, sizeof(cur), (exe_dir && *exe_dir) ? exe_dir : ".");

    for (depth = 0; depth < 5; depth++) {
        char probe1[1024];
        char probe2[1024];
        char probe3[1024];
        char *slash;
        char *bslash;
        char *sep;

        join_path(probe1, sizeof(probe1), cur, "build/ts2/Release/ts2_recomp.exe");
        join_path(probe2, sizeof(probe2), cur, "private/games/ts2/default.xbe");
        join_path(probe3, sizeof(probe3), cur, "ts2_recomp.exe");
        if (collection_file_exists(probe1) || collection_file_exists(probe2) || collection_file_exists(probe3)) {
            copy_str(out, out_sz, cur);
            return 1;
        }

        slash = strrchr(cur, '/');
        bslash = strrchr(cur, '\\');
        sep = (slash > bslash) ? slash : bslash;
        if (!sep || sep == cur)
            break;
#ifdef _WIN32
        if (sep == cur + 2 && cur[1] == ':')
            break;
#endif
        *sep = '\0';
    }

    copy_str(out, out_sz, (exe_dir && *exe_dir) ? exe_dir : ".");
    return 0;
}

void collection_resolve_title_paths(
    const char *root,
    const CollectionConfig *cfg,
    const char *title_id,
    char *exe_out, size_t exe_sz,
    char *launcher_out, size_t launcher_sz,
    char *game_dir_out, size_t game_sz)
{
    int is_ts2 = (title_id && strcmp(title_id, "ts2") == 0);
    const char *base_root = (root && *root) ? root : ".";
#ifdef _WIN32
    const char *exe_mono = is_ts2 ? "build\\ts2\\Release\\ts2_recomp.exe" : "build\\tsfp\\Release\\tsfp_recomp.exe";
    const char *exe_port = is_ts2 ? "ts2_recomp.exe" : "tsfp_recomp.exe";
    const char *lch_mono = is_ts2 ? "build\\ts2\\Release\\ts2_recomp_launcher.exe" : "build\\tsfp\\Release\\tsfp_recomp_launcher.exe";
    const char *lch_port = is_ts2 ? "ts2_recomp_launcher.exe" : "tsfp_recomp_launcher.exe";
#else
    const char *exe_mono = is_ts2 ? "build/ts2/Release/ts2_recomp" : "build/tsfp/Release/tsfp_recomp";
    const char *exe_port = is_ts2 ? "ts2_recomp" : "tsfp_recomp";
    const char *lch_mono = is_ts2 ? "build/ts2/Release/ts2_recomp_launcher" : "build/tsfp/Release/tsfp_recomp_launcher";
    const char *lch_port = is_ts2 ? "ts2_recomp_launcher" : "tsfp_recomp_launcher";
#endif

    if (exe_out && exe_sz > 0) {
        char cand_port[1024];
        join_path(cand_port, sizeof(cand_port), base_root, exe_port);
        if (collection_file_exists(cand_port))
            copy_str(exe_out, exe_sz, cand_port);
        else
            join_path(exe_out, exe_sz, base_root, exe_mono);
    }

    if (launcher_out && launcher_sz > 0) {
        char cand_port[1024];
        join_path(cand_port, sizeof(cand_port), base_root, lch_port);
        if (collection_file_exists(cand_port))
            copy_str(launcher_out, launcher_sz, cand_port);
        else
            join_path(launcher_out, launcher_sz, base_root, lch_mono);
    }

    if (game_dir_out && game_sz > 0) {
        const char *rel = is_ts2 ? (cfg ? cfg->ts2_game_dir : "private/games/ts2")
                                 : (cfg ? cfg->tsfp_game_dir : "private/games/tsfp");
        char cand[1024];
        join_path(cand, sizeof(cand), base_root, rel);
        if (collection_dir_exists(cand)) {
            copy_str(game_dir_out, game_sz, cand);
        } else {
            const char *port_rel = is_ts2 ? "games/ts2" : "games/tsfp";
            char cand_port[1024];
            join_path(cand_port, sizeof(cand_port), base_root, port_rel);
            copy_str(game_dir_out, game_sz, collection_dir_exists(cand_port) ? cand_port : cand);
        }
    }
}

static void clear_env_var(const char *k)
{
#ifdef _WIN32
    _putenv_s(k, "");
#else
    unsetenv(k);
#endif
}

static void set_env_var(const char *k, const char *v)
{
    if (!v || !*v)
        return;
#ifdef _WIN32
    _putenv_s(k, v);
#else
    setenv(k, v, 1);
#endif
}

static void ensure_dirs(const char *path)
{
    char buf[1024];
    size_t i;
    snprintf(buf, sizeof(buf), "%s", path);
    for (i = 0; buf[i]; i++) {
        if ((buf[i] == '/' || buf[i] == '\\') && i > 0) {
#ifdef _WIN32
            if (i == 2 && buf[1] == ':') continue;
#endif
            char ch = buf[i];
            buf[i] = '\0';
            MKDIR_ONE(buf);
            buf[i] = ch;
        }
    }
    MKDIR_ONE(buf);
}

int collection_default_user_dir(char *out, size_t out_sz)
{
    const char *override = getenv("RECOMP_USER_DIR");
    if (!out || out_sz == 0)
        return 0;
    if (override && *override) {
        copy_str(out, out_sz, override);
        return 1;
    }
#ifdef _WIN32
    {
        const char *appdata = getenv("APPDATA");
        if (appdata && *appdata) {
            snprintf(out, out_sz, "%s\\xboxrecomp", appdata);
            return 1;
        }
    }
#else
    {
        const char *xdg = getenv("XDG_CONFIG_HOME");
        if (xdg && *xdg) {
            snprintf(out, out_sz, "%s/xboxrecomp", xdg);
            return 1;
        }
        const char *home = getenv("HOME");
        if (home && *home) {
            snprintf(out, out_sz, "%s/.config/xboxrecomp", home);
            return 1;
        }
    }
#endif
    return 0;
}

static int is_hub_managed_conf_key(const char *line)
{
    static const char *const keys[] = {
        "resolution_scale", "widescreen", "frame_interp", "anisotropy",
        "frame_cap", "mouse_look", "mouse_sensitivity", "mouse_raw", "stick_curve",
        "syslink", "syslink_host", "xlink_safe", "unlock_all", "restorations"
    };
    char buf[256];
    char *s;
    char *eq;
    char *k;
    size_t i;

    if (!line)
        return 0;
    snprintf(buf, sizeof(buf), "%s", line);
    s = trim_ws(buf);
    if (*s == '\0' || *s == '#' || *s == ';')
        return 0;
    eq = strchr(s, '=');
    if (!eq)
        return 0;
    *eq = '\0';
    k = trim_ws(s);
    for (i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        if (strcmp(k, keys[i]) == 0)
            return 1;
    }
    return 0;
}

int collection_write_title_conf(const char *user_dir, const CollectionConfig *eff_cfg, const char *title_id)
{
    char titles_dir[1024];
    char conf_path[1024];
    char preserved[8192];
    size_t preserved_len = 0;
    const char *hex_id;
    int unlock_on;
    FILE *f;

    if (!user_dir || !*user_dir || !eff_cfg || !title_id)
        return 0;
    if (strcmp(title_id, "ts2") == 0) {
        hex_id = "4553000A";
        unlock_on = eff_cfg->ts2_unlock_all ? 1 : 0;
    } else if (strcmp(title_id, "tsfp") == 0) {
        hex_id = "45410066";
        unlock_on = eff_cfg->tsfp_unlock_all ? 1 : 0;
    } else {
        return 0;
    }

    join_path(titles_dir, sizeof(titles_dir), user_dir, "titles");
    ensure_dirs(titles_dir);
    snprintf(conf_path, sizeof(conf_path), "%s%c%s.conf", titles_dir, PATH_SEP, hex_id);

    preserved[0] = '\0';
    f = fopen(conf_path, "r");
    if (f) {
        char line[512];
        while (fgets(line, sizeof(line), f)) {
            char tmp[512];
            char *s;
            snprintf(tmp, sizeof(tmp), "%s", line);
            s = trim_ws(tmp);
            if (*s == '\0' || *s == '#' || *s == ';')
                continue;
            if (is_hub_managed_conf_key(line))
                continue;
            if (preserved_len + strlen(line) + 2 < sizeof(preserved)) {
                size_t l = strlen(line);
                memcpy(preserved + preserved_len, line, l);
                preserved_len += l;
                if (l == 0 || line[l - 1] != '\n')
                    preserved[preserved_len++] = '\n';
                preserved[preserved_len] = '\0';
            }
        }
        fclose(f);
    }

    f = fopen(conf_path, "w");
    if (!f)
        return 0;
    fprintf(f, "# Generated by TimeSplitters 2 & 3 Collection Hub\n");
    if (preserved_len > 0)
        fwrite(preserved, 1, preserved_len, f);
    fprintf(f, "resolution_scale = %d\n", eff_cfg->res_scale);
    fprintf(f, "widescreen = %d\n", eff_cfg->widescreen ? 1 : 0);
    fprintf(f, "widescreen_2d = %s\n", (eff_cfg->widescreen && eff_cfg->widescreen_2d_side) ? "side" : "auto");
    fprintf(f, "fov = %d\n", eff_cfg->fov);
    fprintf(f, "weapon_fov = %d\n", eff_cfg->weapon_fov);
    fprintf(f, "frame_interp = %d\n", eff_cfg->interp_factor);
    fprintf(f, "anisotropy = 16\n");
    fprintf(f, "frame_cap = adaptive\n");
    fprintf(f, "mouse_look = %d\n", eff_cfg->mouse_look ? 1 : 0);
    fprintf(f, "mouse_sensitivity = %d\n", eff_cfg->mouse_sensitivity);
    fprintf(f, "mouse_raw = %d\n", eff_cfg->mouse_raw ? 1 : 0);
    fprintf(f, "stick_curve = %.2f\n", (double)eff_cfg->stick_curve_pct / 100.0);
    fprintf(f, "syslink = %s\n", eff_cfg->syslink_mode[0] ? eff_cfg->syslink_mode : "off");
    if (eff_cfg->syslink_host[0])
        fprintf(f, "syslink_host = %s\n", eff_cfg->syslink_host);
    fprintf(f, "xlink_safe = %d\n", eff_cfg->xlink_safe ? 1 : 0);
    fprintf(f, "restorations = %d\n", eff_cfg->enable_restorations ? 1 : 0);
    fprintf(f, "unlock_all = %d\n", unlock_on);
    fclose(f);
    return 1;
}

int collection_seed_input_bindings(const char *root_dir, const char *user_dir)
{
    char src[1024];
    char dst[1024];
    char buf[4096];
    FILE *fin;
    FILE *fout;
    size_t n;

    if (!root_dir || !*root_dir || !user_dir || !*user_dir)
        return 0;
    join_path(dst, sizeof(dst), user_dir, "input_bindings.json");
    if (collection_file_exists(dst))
        return 1;
    join_path(src, sizeof(src), root_dir, "configs");
    join_path(src, sizeof(src), src, "input_bindings_pc.json");
    fin = fopen(src, "rb");
    if (!fin)
        return 0;
    ensure_dirs(user_dir);
    fout = fopen(dst, "wb");
    if (!fout) {
        fclose(fin);
        return 0;
    }
    while ((n = fread(buf, 1, sizeof(buf), fin)) > 0)
        fwrite(buf, 1, n, fout);
    fclose(fin);
    fclose(fout);
    return 1;
}

int collection_launch_title(
    const char *root_dir,
    const char *title_id,
    const char *exe_path,
    const char *game_dir,
    const CollectionConfig *eff_cfg)
{
    int is_launcher = 0;

    if (!exe_path || !*exe_path)
        return 1;
    is_launcher = (strstr(exe_path, "_launcher") != NULL);

    if (title_id && *title_id && eff_cfg) {
        char user_dir[1024];
        if (!collection_default_user_dir(user_dir, sizeof(user_dir)) && root_dir && *root_dir) {
            join_path(user_dir, sizeof(user_dir), root_dir, "private");
            join_path(user_dir, sizeof(user_dir), user_dir, "user");
        }
        if (user_dir[0]) {
            collection_write_title_conf(user_dir, eff_cfg, title_id);
            collection_seed_input_bindings(root_dir, user_dir);
        }
    }
    if (game_dir && *game_dir)
        set_env_var("RECOMP_GAME_DIR", game_dir);

    if (!is_launcher && eff_cfg) {
        char num[16];
        snprintf(num, sizeof(num), "%d", eff_cfg->res_scale);
        set_env_var("RECOMP_RES_SCALE", num);
        set_env_var("RECOMP_WIDESCREEN", eff_cfg->widescreen ? "1" : "0");
        set_env_var("RECOMP_WIDESCREEN_2D", (eff_cfg->widescreen && eff_cfg->widescreen_2d_side) ? "side" : "auto");
        snprintf(num, sizeof(num), "%d", eff_cfg->fov);
        set_env_var("RECOMP_FOV", num);
        snprintf(num, sizeof(num), "%d", eff_cfg->weapon_fov);
        set_env_var("RECOMP_WEAPON_FOV", num);
        snprintf(num, sizeof(num), "%d", eff_cfg->interp_factor);
        set_env_var("RECOMP_FRAME_INTERP", num);
        set_env_var("RECOMP_ANISO", "16");
        set_env_var("RECOMP_FPS_CAP", "adaptive");
        set_env_var("RECOMP_MOUSE_LOOK", eff_cfg->mouse_look ? "1" : "0");
        snprintf(num, sizeof(num), "%d", eff_cfg->mouse_sensitivity);
        set_env_var("RECOMP_MOUSE_SENSITIVITY", num);
        set_env_var("RECOMP_MOUSE_RAW", eff_cfg->mouse_raw ? "1" : "0");
        snprintf(num, sizeof(num), "%.2f", (double)eff_cfg->stick_curve_pct / 100.0);
        set_env_var("RECOMP_STICK_CURVE", num);
    } else {
        clear_env_var("RECOMP_RES_SCALE");
        clear_env_var("RECOMP_WIDESCREEN");
        clear_env_var("RECOMP_WIDESCREEN_2D");
        clear_env_var("RECOMP_FOV");
        clear_env_var("RECOMP_WEAPON_FOV");
        clear_env_var("RECOMP_FRAME_INTERP");
        clear_env_var("RECOMP_ANISO");
        clear_env_var("RECOMP_FPS_CAP");
        clear_env_var("RECOMP_MOUSE_LOOK");
        clear_env_var("RECOMP_MOUSE_SENSITIVITY");
        clear_env_var("RECOMP_MOUSE_RAW");
        clear_env_var("RECOMP_STICK_CURVE");
    }
    if (eff_cfg && strcmp(eff_cfg->syslink_mode, "off") != 0 && *eff_cfg->syslink_mode) {
        set_env_var("RECOMP_SYSLINK", eff_cfg->syslink_mode);
        if (*eff_cfg->syslink_host)
            set_env_var("RECOMP_SYSLINK_HOST", eff_cfg->syslink_host);
        else
            clear_env_var("RECOMP_SYSLINK_HOST");
    } else {
        clear_env_var("RECOMP_SYSLINK");
        clear_env_var("RECOMP_SYSLINK_HOST");
    }
    if (eff_cfg && *eff_cfg->xbox_lan_key_path)
        set_env_var("RECOMP_XBOX_LAN_KEY", eff_cfg->xbox_lan_key_path);
    else
        clear_env_var("RECOMP_XBOX_LAN_KEY");
    if (eff_cfg && *eff_cfg->pad_api)
        set_env_var("RECOMP_PAD_API", eff_cfg->pad_api);
    if (eff_cfg && eff_cfg->audio_gain_pct > 0) {
        char gain_buf[32];
        snprintf(gain_buf, sizeof(gain_buf), "%.2f", (double)eff_cfg->audio_gain_pct / 100.0);
        set_env_var("RECOMP_AUDIO_GAIN", gain_buf);
    }
    if (eff_cfg && title_id) {
        int unlock_on = (strcmp(title_id, "ts2") == 0)
            ? (eff_cfg->ts2_unlock_all ? 1 : 0)
            : (eff_cfg->tsfp_unlock_all ? 1 : 0);
        set_env_var("RECOMP_UNLOCK_ALL", unlock_on ? "1" : "0");
        set_env_var("RECOMP_XLINK_SAFE", eff_cfg->xlink_safe ? "1" : "0");
        set_env_var("RECOMP_RESTORATIONS", eff_cfg->enable_restorations ? "1" : "0");
        if (eff_cfg->xlink_safe) {
            clear_env_var("RECOMP_MODS");
        } else if (root_dir && *root_dir) {
            char mods_dir[1024];
            join_path(mods_dir, sizeof(mods_dir), root_dir, "mods");
            join_path(mods_dir, sizeof(mods_dir), mods_dir, title_id);
            if (collection_dir_exists(mods_dir))
                set_env_var("RECOMP_MODS", mods_dir);
        }
        if (unlock_on && root_dir && *root_dir) {
            char test_save_dir[1024];
            join_path(test_save_dir, sizeof(test_save_dir), root_dir, "private");
            join_path(test_save_dir, sizeof(test_save_dir), test_save_dir, "user");
            join_path(test_save_dir, sizeof(test_save_dir), test_save_dir, "test_saves_100pct");
            join_path(test_save_dir, sizeof(test_save_dir), test_save_dir, title_id);
            ensure_dirs(test_save_dir);
            set_env_var("RECOMP_SAVE_DIR", test_save_dir);
        } else {
            clear_env_var("RECOMP_SAVE_DIR");
        }
    }

#ifdef _WIN32
    {
        STARTUPINFOA si;
        PROCESS_INFORMATION pi;
        DWORD exit_code = 0;

        memset(&si, 0, sizeof(si));
        si.cb = sizeof(si);
        if (!CreateProcessA(exe_path, NULL, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
            fprintf(stderr, "error: failed to launch %s (Win32 error %lu)\n", exe_path, GetLastError());
            return 1;
        }
        WaitForSingleObject(pi.hProcess, INFINITE);
        GetExitCodeProcess(pi.hProcess, &exit_code);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return (int)exit_code;
    }
#else
    {
        char cmd[1024];
        snprintf(cmd, sizeof(cmd), "\"%s\"", exe_path);
        return system(cmd);
    }
#endif
}

static int detect_display_height(void)
{
#ifdef _WIN32
    int h = GetSystemMetrics(SM_CYSCREEN);
    if (h > 0)
        return h;
#endif
    return 1080;
}

int collection_native_res_scale(int display_height)
{
    int scale;
    if (display_height <= 0)
        display_height = 1080;
    scale = (display_height + 479) / 480;
    if (scale < 1) scale = 1;
    if (scale > 6) scale = 6;
    return scale;
}

void collection_config_defaults(CollectionConfig *cfg)
{
    if (!cfg)
        return;
    memset(cfg, 0, sizeof(*cfg));
    cfg->xlink_safe = 0;
    cfg->sim_hz = 60;
    cfg->interp_factor = 2;
    cfg->widescreen = 1;
    cfg->res_scale = 0; /* 0 = Auto-match native display */
    cfg->enable_restorations = 1;
    cfg->audio_gain_pct = 100;
    cfg->mouse_look = 1;
    cfg->mouse_sensitivity = 100;
    cfg->mouse_raw = 1;
    cfg->stick_curve_pct = 125;
    cfg->ts2_unlock_all = 0;
    cfg->tsfp_unlock_all = 0;
    cfg->fov = 0;
    cfg->weapon_fov = 0;
    cfg->widescreen_2d_side = 1;
    copy_str(cfg->pad_api, sizeof(cfg->pad_api), "sdl");
    copy_str(cfg->syslink_mode, sizeof(cfg->syslink_mode), "off");
    copy_str(cfg->ts2_game_dir, sizeof(cfg->ts2_game_dir), "private/games/ts2");
    copy_str(cfg->tsfp_game_dir, sizeof(cfg->tsfp_game_dir), "private/games/tsfp");
}

void collection_effective_config(const CollectionConfig *in, CollectionConfig *out)
{
    if (!in || !out)
        return;
    *out = *in;
    if (out->res_scale <= 0)
        out->res_scale = collection_native_res_scale(detect_display_height());
    if (out->res_scale > 8) out->res_scale = 8;
    if (out->interp_factor < 1) out->interp_factor = 1;
    if (out->interp_factor > 4) out->interp_factor = 4;
    if (out->sim_hz < 30) out->sim_hz = 60;
    if (out->audio_gain_pct < 50) out->audio_gain_pct = 50;
    if (out->audio_gain_pct > 200) out->audio_gain_pct = 200;
    if (out->mouse_sensitivity < 25) out->mouse_sensitivity = 25;
    if (out->mouse_sensitivity > 400) out->mouse_sensitivity = 400;
    if (out->stick_curve_pct < 100) out->stick_curve_pct = 100;
    if (out->stick_curve_pct > 300) out->stick_curve_pct = 300;
    if (out->fov != 0) {
        if (out->fov < 45) out->fov = 45;
        if (out->fov > 120) out->fov = 120;
    }
    if (out->weapon_fov != 0) {
        if (out->weapon_fov < 30) out->weapon_fov = 30;
        if (out->weapon_fov > 90) out->weapon_fov = 90;
    }
    if (strcmp(out->pad_api, "xinput") != 0)
        copy_str(out->pad_api, sizeof(out->pad_api), "sdl");

    if (out->xlink_safe) {
        /* XLink-Safe Mode: lock simulation to retail 60 Hz and disable wire-breaking
         * cut-content restorations, while preserving client-side visual/input enhancements. */
        out->sim_hz = 60;
        out->enable_restorations = 0;
    }
}

int collection_config_load(const char *path, CollectionConfig *cfg)
{
    FILE *f;
    char line[1024];

    if (!path || !cfg)
        return 0;
    collection_config_defaults(cfg);
    f = fopen(path, "r");
    if (!f)
        return 0;

    while (fgets(line, sizeof(line), f)) {
        char *eq;
        char *k;
        char *v;
        char *s = trim_ws(line);
        if (*s == '\0' || *s == '#' || *s == ';')
            continue;
        eq = strchr(s, '=');
        if (!eq)
            continue;
        *eq = '\0';
        k = trim_ws(s);
        v = trim_ws(eq + 1);

        if (strcmp(k, "xlink_safe") == 0) cfg->xlink_safe = atoi(v) != 0;
        else if (strcmp(k, "sim_hz") == 0) cfg->sim_hz = atoi(v);
        else if (strcmp(k, "interp_factor") == 0) cfg->interp_factor = atoi(v);
        else if (strcmp(k, "widescreen") == 0) cfg->widescreen = atoi(v) != 0;
        else if (strcmp(k, "res_scale") == 0) cfg->res_scale = atoi(v);
        else if (strcmp(k, "enable_restorations") == 0) cfg->enable_restorations = atoi(v) != 0;
        else if (strcmp(k, "audio_gain_pct") == 0) cfg->audio_gain_pct = atoi(v);
        else if (strcmp(k, "mouse_look") == 0) cfg->mouse_look = atoi(v) != 0;
        else if (strcmp(k, "mouse_sensitivity") == 0) cfg->mouse_sensitivity = atoi(v);
        else if (strcmp(k, "mouse_raw") == 0) cfg->mouse_raw = atoi(v) != 0;
        else if (strcmp(k, "stick_curve_pct") == 0) cfg->stick_curve_pct = atoi(v);
        else if (strcmp(k, "ts2_unlock_all") == 0) cfg->ts2_unlock_all = atoi(v) != 0;
        else if (strcmp(k, "tsfp_unlock_all") == 0) cfg->tsfp_unlock_all = atoi(v) != 0;
        else if (strcmp(k, "fov") == 0) cfg->fov = atoi(v);
        else if (strcmp(k, "weapon_fov") == 0) cfg->weapon_fov = atoi(v);
        else if (strcmp(k, "widescreen_2d_side") == 0) cfg->widescreen_2d_side = atoi(v) != 0;
        else if (strcmp(k, "pad_api") == 0) copy_str(cfg->pad_api, sizeof(cfg->pad_api), v);
        else if (strcmp(k, "syslink_mode") == 0) copy_str(cfg->syslink_mode, sizeof(cfg->syslink_mode), v);
        else if (strcmp(k, "syslink_host") == 0) copy_str(cfg->syslink_host, sizeof(cfg->syslink_host), v);
        else if (strcmp(k, "xbox_lan_key_path") == 0) copy_str(cfg->xbox_lan_key_path, sizeof(cfg->xbox_lan_key_path), v);
        else if (strcmp(k, "ts2_game_dir") == 0) copy_str(cfg->ts2_game_dir, sizeof(cfg->ts2_game_dir), v);
        else if (strcmp(k, "tsfp_game_dir") == 0) copy_str(cfg->tsfp_game_dir, sizeof(cfg->tsfp_game_dir), v);
    }

    fclose(f);
    return 1;
}

int collection_config_save(const char *path, const CollectionConfig *cfg)
{
    FILE *f;
    if (!path || !cfg)
        return 0;
    f = fopen(path, "w");
    if (!f)
        return 0;
    fprintf(f, "# TimeSplitters 2 & 3 Collection Configuration\n");
    fprintf(f, "xlink_safe = %d\n", cfg->xlink_safe ? 1 : 0);
    fprintf(f, "sim_hz = %d\n", cfg->sim_hz);
    fprintf(f, "interp_factor = %d\n", cfg->interp_factor);
    fprintf(f, "widescreen = %d\n", cfg->widescreen ? 1 : 0);
    fprintf(f, "res_scale = %d\n", cfg->res_scale);
    fprintf(f, "enable_restorations = %d\n", cfg->enable_restorations ? 1 : 0);
    fprintf(f, "audio_gain_pct = %d\n", cfg->audio_gain_pct);
    fprintf(f, "mouse_look = %d\n", cfg->mouse_look ? 1 : 0);
    fprintf(f, "mouse_sensitivity = %d\n", cfg->mouse_sensitivity);
    fprintf(f, "mouse_raw = %d\n", cfg->mouse_raw ? 1 : 0);
    fprintf(f, "stick_curve_pct = %d\n", cfg->stick_curve_pct);
    fprintf(f, "ts2_unlock_all = %d\n", cfg->ts2_unlock_all ? 1 : 0);
    fprintf(f, "tsfp_unlock_all = %d\n", cfg->tsfp_unlock_all ? 1 : 0);
    fprintf(f, "fov = %d\n", cfg->fov);
    fprintf(f, "weapon_fov = %d\n", cfg->weapon_fov);
    fprintf(f, "widescreen_2d_side = %d\n", cfg->widescreen_2d_side ? 1 : 0);
    fprintf(f, "pad_api = %s\n", cfg->pad_api);
    fprintf(f, "syslink_mode = %s\n", cfg->syslink_mode);
    fprintf(f, "syslink_host = %s\n", cfg->syslink_host);
    fprintf(f, "xbox_lan_key_path = %s\n", cfg->xbox_lan_key_path);
    fprintf(f, "ts2_game_dir = %s\n", cfg->ts2_game_dir);
    fprintf(f, "tsfp_game_dir = %s\n", cfg->tsfp_game_dir);
    fclose(f);
    return 1;
}
