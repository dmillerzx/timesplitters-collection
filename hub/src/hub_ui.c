#include "hub_ui.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>

/* Compact 8x8 ASCII bitmap font (0x20..0x7E) for self-contained SDL3 surface UI. */
static const uint8_t FONT8X8[95][8] = {
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, /* ' ' */
    {0x18,0x3C,0x3C,0x18,0x18,0x00,0x18,0x00}, /* '!' */
    {0x6C,0x6C,0x24,0x00,0x00,0x00,0x00,0x00}, /* '"' */
    {0x6C,0x6C,0xFE,0x6C,0xFE,0x6C,0x6C,0x00}, /* '#' */
    {0x18,0x3E,0x60,0x3C,0x06,0x7C,0x18,0x00}, /* '$' */
    {0x00,0xC6,0xCC,0x18,0x30,0x66,0xC6,0x00}, /* '%' */
    {0x38,0x6C,0x38,0x76,0xDC,0xCC,0x76,0x00}, /* '&' */
    {0x18,0x18,0x30,0x00,0x00,0x00,0x00,0x00}, /* ''' */
    {0x0C,0x18,0x30,0x30,0x30,0x18,0x0C,0x00}, /* '(' */
    {0x30,0x18,0x0C,0x0C,0x0C,0x18,0x30,0x00}, /* ')' */
    {0x00,0x66,0x3C,0xFF,0x3C,0x66,0x00,0x00}, /* '*' */
    {0x00,0x18,0x18,0x7E,0x18,0x18,0x00,0x00}, /* '+' */
    {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x30}, /* ',' */
    {0x00,0x00,0x00,0x7E,0x00,0x00,0x00,0x00}, /* '-' */
    {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00}, /* '.' */
    {0x06,0x0C,0x18,0x30,0x60,0xC0,0x80,0x00}, /* '/' */
    {0x7C,0xC6,0xCE,0xD6,0xE6,0xC6,0x7C,0x00}, /* '0' */
    {0x18,0x38,0x18,0x18,0x18,0x18,0x7E,0x00}, /* '1' */
    {0x7C,0xC6,0x06,0x1C,0x30,0x66,0xFE,0x00}, /* '2' */
    {0x7C,0xC6,0x06,0x3C,0x06,0xC6,0x7C,0x00}, /* '3' */
    {0x1C,0x3C,0x6C,0xCC,0xFE,0x0C,0x1E,0x00}, /* '4' */
    {0xFE,0xC0,0xFC,0x06,0x06,0xC6,0x7C,0x00}, /* '5' */
    {0x38,0x60,0xC0,0xFC,0xC6,0xC6,0x7C,0x00}, /* '6' */
    {0xFE,0xC6,0x0C,0x18,0x30,0x30,0x30,0x00}, /* '7' */
    {0x7C,0xC6,0xC6,0x7C,0xC6,0xC6,0x7C,0x00}, /* '8' */
    {0x7C,0xC6,0xC6,0x7E,0x06,0x0C,0x78,0x00}, /* '9' */
    {0x00,0x18,0x18,0x00,0x00,0x18,0x18,0x00}, /* ':' */
    {0x00,0x18,0x18,0x00,0x00,0x18,0x18,0x30}, /* ';' */
    {0x0C,0x18,0x30,0x60,0x30,0x18,0x0C,0x00}, /* '<' */
    {0x00,0x00,0x7E,0x00,0x00,0x7E,0x00,0x00}, /* '=' */
    {0x60,0x30,0x18,0x0C,0x18,0x30,0x60,0x00}, /* '>' */
    {0x7C,0xC6,0x0C,0x18,0x18,0x00,0x18,0x00}, /* '?' */
    {0x7C,0xC6,0xDE,0xDE,0xDE,0xC0,0x78,0x00}, /* '@' */
    {0x38,0x6C,0xC6,0xFE,0xC6,0xC6,0xC6,0x00}, /* 'A' */
    {0xFC,0x66,0x66,0x7C,0x66,0x66,0xFC,0x00}, /* 'B' */
    {0x3C,0x66,0xC0,0xC0,0xC0,0x66,0x3C,0x00}, /* 'C' */
    {0xF8,0x6C,0x66,0x66,0x66,0x6C,0xF8,0x00}, /* 'D' */
    {0xFE,0x62,0x68,0x78,0x68,0x62,0xFE,0x00}, /* 'E' */
    {0xFE,0x62,0x68,0x78,0x68,0x60,0xF0,0x00}, /* 'F' */
    {0x3C,0x66,0xC0,0xC0,0xCE,0x66,0x3E,0x00}, /* 'G' */
    {0xC6,0xC6,0xC6,0xFE,0xC6,0xC6,0xC6,0x00}, /* 'H' */
    {0x3C,0x18,0x18,0x18,0x18,0x18,0x3C,0x00}, /* 'I' */
    {0x1E,0x0C,0x0C,0x0C,0xCC,0xCC,0x78,0x00}, /* 'J' */
    {0xE6,0x66,0x6C,0x78,0x6C,0x66,0xE6,0x00}, /* 'K' */
    {0xF0,0x60,0x60,0x60,0x62,0x66,0xFE,0x00}, /* 'L' */
    {0xC6,0xEE,0xFE,0xFE,0xD6,0xC6,0xC6,0x00}, /* 'M' */
    {0xC6,0xE6,0xF6,0xDE,0xCE,0xC6,0xC6,0x00}, /* 'N' */
    {0x7C,0xC6,0xC6,0xC6,0xC6,0xC6,0x7C,0x00}, /* 'O' */
    {0xFC,0x66,0x66,0x7C,0x60,0x60,0xF0,0x00}, /* 'P' */
    {0x7C,0xC6,0xC6,0xC6,0xD6,0xDE,0x7C,0x06}, /* 'Q' */
    {0xFC,0x66,0x66,0x7C,0x6C,0x66,0xE6,0x00}, /* 'R' */
    {0x7C,0xC6,0x60,0x38,0x0C,0xC6,0x7C,0x00}, /* 'S' */
    {0x7E,0x5A,0x18,0x18,0x18,0x18,0x3C,0x00}, /* 'T' */
    {0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0x7C,0x00}, /* 'U' */
    {0xC6,0xC6,0xC6,0xC6,0x6C,0x38,0x10,0x00}, /* 'V' */
    {0xC6,0xC6,0xD6,0xFE,0xFE,0xEE,0xC6,0x00}, /* 'W' */
    {0xC6,0x6C,0x38,0x38,0x6C,0xC6,0xC6,0x00}, /* 'X' */
    {0x66,0x66,0x66,0x3C,0x18,0x18,0x3C,0x00}, /* 'Y' */
    {0xFE,0x86,0x0C,0x18,0x30,0x62,0xFE,0x00}, /* 'Z' */
    {0x3C,0x30,0x30,0x30,0x30,0x30,0x3C,0x00}, /* '[' */
    {0xC0,0x60,0x30,0x18,0x0C,0x06,0x02,0x00}, /* '\' */
    {0x3C,0x0C,0x0C,0x0C,0x0C,0x0C,0x3C,0x00}, /* ']' */
    {0x10,0x38,0x6C,0xC6,0x00,0x00,0x00,0x00}, /* '^' */
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF}, /* '_' */
    {0x30,0x18,0x0C,0x00,0x00,0x00,0x00,0x00}, /* '`' */
    {0x00,0x00,0x78,0x0C,0x7C,0xCC,0x76,0x00}, /* 'a' */
    {0xE0,0x60,0x7C,0x66,0x66,0x66,0xDC,0x00}, /* 'b' */
    {0x00,0x00,0x7C,0xC6,0xC0,0xC6,0x7C,0x00}, /* 'c' */
    {0x1C,0x0C,0x7C,0xCC,0xCC,0xCC,0x76,0x00}, /* 'd' */
    {0x00,0x00,0x7C,0xC6,0xFE,0xC0,0x7C,0x00}, /* 'e' */
    {0x38,0x6C,0x60,0xF8,0x60,0x60,0xF0,0x00}, /* 'f' */
    {0x00,0x00,0x76,0xCC,0xCC,0x7C,0x0C,0xF8}, /* 'g' */
    {0xE0,0x60,0x6C,0x76,0x66,0x66,0xE6,0x00}, /* 'h' */
    {0x18,0x00,0x38,0x18,0x18,0x18,0x3C,0x00}, /* 'i' */
    {0x06,0x00,0x0E,0x06,0x06,0x66,0x66,0x3C}, /* 'j' */
    {0xE0,0x60,0x66,0x6C,0x78,0x6C,0xE6,0x00}, /* 'k' */
    {0x38,0x18,0x18,0x18,0x18,0x18,0x3C,0x00}, /* 'l' */
    {0x00,0x00,0xEC,0xFE,0xD6,0xD6,0xC6,0x00}, /* 'm' */
    {0x00,0x00,0xDC,0x66,0x66,0x66,0x66,0x00}, /* 'n' */
    {0x00,0x00,0x7C,0xC6,0xC6,0xC6,0x7C,0x00}, /* 'o' */
    {0x00,0x00,0xDC,0x66,0x66,0x7C,0x60,0xF0}, /* 'p' */
    {0x00,0x00,0x76,0xCC,0xCC,0x7C,0x0C,0x1E}, /* 'q' */
    {0x00,0x00,0xDC,0x76,0x60,0x60,0xF0,0x00}, /* 'r' */
    {0x00,0x00,0x7C,0xC0,0x7C,0x06,0xFC,0x00}, /* 's' */
    {0x30,0x30,0xFC,0x30,0x30,0x36,0x1C,0x00}, /* 't' */
    {0x00,0x00,0xCC,0xCC,0xCC,0xCC,0x76,0x00}, /* 'u' */
    {0x00,0x00,0xC6,0xC6,0xC6,0x6C,0x38,0x00}, /* 'v' */
    {0x00,0x00,0xC6,0xD6,0xFE,0xFE,0x6C,0x00}, /* 'w' */
    {0x00,0x00,0xC6,0x6C,0x38,0x6C,0xC6,0x00}, /* 'x' */
    {0x00,0x00,0xC6,0xC6,0xC6,0x7E,0x06,0xFC}, /* 'y' */
    {0x00,0x00,0xFE,0x8C,0x18,0x32,0xFE,0x00}, /* 'z' */
    {0x0E,0x18,0x18,0x70,0x18,0x18,0x0E,0x00}, /* '{' */
    {0x18,0x18,0x18,0x00,0x18,0x18,0x18,0x00}, /* '|' */
    {0x70,0x18,0x18,0x0E,0x18,0x18,0x70,0x00}, /* '}' */
    {0x76,0xDC,0x00,0x00,0x00,0x00,0x00,0x00}, /* '~' */
};

static Uint32 map_rgb(SDL_Surface *s, uint8_t r, uint8_t g, uint8_t b)
{
    return SDL_MapSurfaceRGB(s, r, g, b);
}

static void fill_rect(SDL_Surface *s, int x, int y, int w, int h, uint8_t r, uint8_t g, uint8_t b)
{
    SDL_Rect rc = {x, y, w, h};
    SDL_FillSurfaceRect(s, &rc, map_rgb(s, r, g, b));
}

static void stroke_rect(SDL_Surface *s, int x, int y, int w, int h, int t, uint8_t r, uint8_t g, uint8_t b)
{
    fill_rect(s, x, y, w, t, r, g, b);
    fill_rect(s, x, y + h - t, w, t, r, g, b);
    fill_rect(s, x, y, t, h, r, g, b);
    fill_rect(s, x + w - t, y, t, h, r, g, b);
}

static void draw_text(SDL_Surface *s, int x, int y, int scale, const char *txt, uint8_t r, uint8_t g, uint8_t b)
{
    Uint32 col = map_rgb(s, r, g, b);
    int cx = x;
    while (*txt) {
        unsigned char c = (unsigned char)*txt++;
        if (c == '\n') {
            cx = x;
            y += 10 * scale;
            continue;
        }
        if (c < 0x20 || c > 0x7E) c = '?';
        const uint8_t *glyph = FONT8X8[c - 0x20];
        for (int row = 0; row < 8; row++) {
            uint8_t bits = glyph[row];
            for (int colbit = 0; colbit < 8; colbit++) {
                if (bits & (0x80 >> colbit)) {
                    SDL_Rect px = {cx + colbit * scale, y + row * scale, scale, scale};
                    SDL_FillSurfaceRect(s, &px, col);
                }
            }
        }
        cx += 8 * scale;
    }
}

typedef struct TitleInfo {
    const char *id;
    const char *title;
    const char *subtitle;
    char exe_path[1024];
    char launcher_path[1024];
    char game_dir[1024];
    int ready;
    int has_launcher;
} TitleInfo;

static void refresh_titles(const char *root_dir, const CollectionConfig *cfg, TitleInfo titles[2])
{
    titles[0].id = "ts2";
    titles[0].title = "TIMESPLITTERS 2";
    titles[0].subtitle = "Original Xbox (USA) - 0x4553000A";
    titles[1].id = "tsfp";
    titles[1].title = "TS: FUTURE PERFECT";
    titles[1].subtitle = "Original Xbox (USA) - 0x45410066";

    for (int i = 0; i < 2; i++) {
        collection_resolve_title_paths(
            root_dir, cfg, titles[i].id,
            titles[i].exe_path, sizeof(titles[i].exe_path),
            titles[i].launcher_path, sizeof(titles[i].launcher_path),
            titles[i].game_dir, sizeof(titles[i].game_dir));
        titles[i].ready = collection_file_exists(titles[i].exe_path) && collection_dir_exists(titles[i].game_dir);
        titles[i].has_launcher = collection_file_exists(titles[i].launcher_path);
    }
}

static int pt_in(int px, int py, SDL_Rect r)
{
    return px >= r.x && px < r.x + r.w && py >= r.y && py < r.y + r.h;
}

static void cycle_syslink(CollectionConfig *cfg)
{
    if (strcmp(cfg->syslink_mode, "off") == 0) snprintf(cfg->syslink_mode, sizeof(cfg->syslink_mode), "host");
    else if (strcmp(cfg->syslink_mode, "host") == 0) snprintf(cfg->syslink_mode, sizeof(cfg->syslink_mode), "join");
    else if (strcmp(cfg->syslink_mode, "join") == 0) snprintf(cfg->syslink_mode, sizeof(cfg->syslink_mode), "udp");
    else snprintf(cfg->syslink_mode, sizeof(cfg->syslink_mode), "off");
}

static void cycle_pad_api(CollectionConfig *cfg)
{
    if (strcmp(cfg->pad_api, "xinput") == 0) snprintf(cfg->pad_api, sizeof(cfg->pad_api), "sdl");
    else snprintf(cfg->pad_api, sizeof(cfg->pad_api), "xinput");
}

static void cycle_audio_gain(CollectionConfig *cfg)
{
    if (cfg->audio_gain_pct < 150) cfg->audio_gain_pct = 150;
    else if (cfg->audio_gain_pct < 200) cfg->audio_gain_pct = 200;
    else cfg->audio_gain_pct = 100;
}

static void sync_all_title_confs(const CollectionConfig *cfg)
{
    CollectionConfig eff;
    char user_dir[1024];
    if (!cfg)
        return;
    if (!collection_default_user_dir(user_dir, sizeof(user_dir)))
        return;
    collection_effective_config(cfg, &eff);
    collection_write_title_conf(user_dir, &eff, "ts2");
    collection_write_title_conf(user_dir, &eff, "tsfp");
}

static void apply_option(int oi, CollectionConfig *cfg, const char *cfg_path)
{
    if (oi == 0) cfg->xlink_safe = !cfg->xlink_safe;
    else if (oi == 1) cfg->res_scale = (cfg->res_scale >= 6) ? 0 : cfg->res_scale + 1;
    else if (oi == 2) cfg->widescreen = !cfg->widescreen;
    else if (oi == 3) cfg->interp_factor = (cfg->interp_factor >= 4) ? 1 : cfg->interp_factor + 1;
    else if (oi == 4 && !cfg->xlink_safe) cfg->enable_restorations = !cfg->enable_restorations;
    else if (oi == 5) cycle_syslink(cfg);
    else if (oi == 6) cycle_pad_api(cfg);
    else if (oi == 7) cycle_audio_gain(cfg);
    collection_config_save(cfg_path, cfg);
    sync_all_title_confs(cfg);
}

static void scan_hub_pad(SDL_Gamepad **pad, char *pad_label, size_t pad_sz)
{
    if (*pad && !SDL_GamepadConnected(*pad)) {
        SDL_CloseGamepad(*pad);
        *pad = NULL;
    }
    if (!*pad) {
        int count = 0;
        SDL_JoystickID *joys = SDL_GetGamepads(&count);
        if (joys && count > 0) {
            *pad = SDL_OpenGamepad(joys[0]);
        }
        if (joys) SDL_free(joys);
    }
    if (*pad) {
        const char *name = SDL_GetGamepadName(*pad);
        snprintf(pad_label, pad_sz, "PAD 1: %.42s", name ? name : "Connected");
    } else {
        snprintf(pad_label, pad_sz, "PAD 1: NONE (Keyboard)");
    }
}

static void launch_and_wait(SDL_Window *win, SDL_Gamepad **pad, char *pad_label, size_t pad_sz,
                            const char *root_dir, const char *title_id,
                            const char *cfg_path, const CollectionConfig *raw_cfg,
                            const char *exe, const char *game_dir, char *status_msg, size_t status_sz)
{
    CollectionConfig eff;
    collection_effective_config(raw_cfg, &eff);
    collection_config_save(cfg_path, raw_cfg);

    /* Release Hub's gamepad & HID subsystem before spawning the child game so the
     * child has exclusive, conflict-free access to controllers on Windows/SDL3. */
    if (*pad) {
        SDL_CloseGamepad(*pad);
        *pad = NULL;
    }
    SDL_QuitSubSystem(SDL_INIT_GAMEPAD);

    SDL_HideWindow(win);
    int rc = collection_launch_title(root_dir, title_id, exe, game_dir, &eff);
    SDL_ShowWindow(win);
    SDL_RaiseWindow(win);

    SDL_InitSubSystem(SDL_INIT_GAMEPAD);
    scan_hub_pad(pad, pad_label, pad_sz);

    if (rc == 0)
        snprintf(status_msg, status_sz, "Returned from session cleanly (exit 0).");
    else
        snprintf(status_msg, status_sz, "Session exited with code %d.", rc);
}

int hub_ui_run(const char *root_dir, const char *cfg_path, CollectionConfig *cfg)
{
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }

    SDL_Window *win = SDL_CreateWindow("TimeSplitters 2 & 3 Collection Hub", 960, 600, 0);
    if (!win) {
        SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    TitleInfo titles[2];
    refresh_titles(root_dir, cfg, titles);

    SDL_Gamepad *pad = NULL;
    char pad_label[64] = "";
    scan_hub_pad(&pad, pad_label, sizeof(pad_label));
    Uint64 next_pad_scan = SDL_GetTicks() + 500;

    /* Focus indices:
     *   0 = TS2 Play,  1 = TS2 Settings,  2 = TS2 100% Test Profile
     *   3 = TSFP Play, 4 = TSFP Settings, 5 = TSFP 100% Test Profile
     *   6..13 = 8 Config option buttons */
    int focus = 0;
    int running = 1;
    int mx = 0, my = 0;
    char status_msg[256] = "Select a title to play, or press Tab / X to toggle XLink-Safe Mode.";

    const SDL_Rect btn_play[2]   = {{64, 276, 200, 44}, {516, 276, 200, 44}};
    const SDL_Rect btn_sett[2]   = {{280, 276, 164, 44}, {732, 276, 164, 44}};
    const SDL_Rect btn_unlock[2] = {{64, 228, 380, 32}, {516, 228, 380, 32}};
    const SDL_Rect btn_opts[8] = {
        {44,  388, 208, 52}, {268, 388, 208, 52}, {492, 388, 208, 52}, {716, 388, 208, 52},
        {44,  456, 208, 52}, {268, 456, 208, 52}, {492, 456, 208, 52}, {716, 456, 208, 52},
    };

    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_EVENT_QUIT) {
                running = 0;
            } else if (ev.type == SDL_EVENT_GAMEPAD_ADDED || ev.type == SDL_EVENT_GAMEPAD_REMOVED) {
                scan_hub_pad(&pad, pad_label, sizeof(pad_label));
            } else if (ev.type == SDL_EVENT_MOUSE_MOTION) {
                mx = (int)ev.motion.x;
                my = (int)ev.motion.y;
            } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN && ev.button.button == SDL_BUTTON_LEFT) {
                int cx = (int)ev.button.x, cy = (int)ev.button.y;
                for (int i = 0; i < 2; i++) {
                    if (pt_in(cx, cy, btn_play[i])) {
                        focus = i * 3;
                        if (titles[i].ready)
                            launch_and_wait(win, &pad, pad_label, sizeof(pad_label), root_dir, titles[i].id, cfg_path, cfg,
                                            titles[i].exe_path, titles[i].game_dir, status_msg, sizeof(status_msg));
                        else
                            snprintf(status_msg, sizeof(status_msg), "%s executable or game files missing.", titles[i].title);
                    } else if (pt_in(cx, cy, btn_sett[i])) {
                        focus = i * 3 + 1;
                        if (titles[i].has_launcher)
                            launch_and_wait(win, &pad, pad_label, sizeof(pad_label), root_dir, titles[i].id, cfg_path, cfg,
                                            titles[i].launcher_path, titles[i].game_dir, status_msg, sizeof(status_msg));
                        else
                            snprintf(status_msg, sizeof(status_msg), "%s settings launcher not found.", titles[i].title);
                    } else if (pt_in(cx, cy, btn_unlock[i])) {
                        focus = i * 3 + 2;
                        if (i == 0) cfg->ts2_unlock_all = !cfg->ts2_unlock_all;
                        else cfg->tsfp_unlock_all = !cfg->tsfp_unlock_all;
                        collection_config_save(cfg_path, cfg);
                        sync_all_title_confs(cfg);
                        snprintf(status_msg, sizeof(status_msg), "%s 100%% Test Profile %s.",
                                 titles[i].title,
                                 (i == 0 ? cfg->ts2_unlock_all : cfg->tsfp_unlock_all) ? "ON (isolated save)" : "OFF (normal save)");
                    }
                }
                for (int i = 0; i < 8; i++) {
                    if (pt_in(cx, cy, btn_opts[i])) {
                        focus = 6 + i;
                        apply_option(i, cfg, cfg_path);
                    }
                }
            } else if (ev.type == SDL_EVENT_KEY_DOWN || ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                int activate = 0;
                if (ev.type == SDL_EVENT_KEY_DOWN) {
                    SDL_Keycode k = ev.key.key;
                    if (k == SDLK_ESCAPE) running = 0;
                    else if (k == SDLK_TAB) { cfg->xlink_safe = !cfg->xlink_safe; collection_config_save(cfg_path, cfg); }
                    else if (k == SDLK_RIGHT) focus = (focus + 1) % 14;
                    else if (k == SDLK_LEFT) focus = (focus + 13) % 14;
                    else if (k == SDLK_DOWN) focus = (focus < 6) ? 6 : (focus < 10 ? focus + 4 : focus);
                    else if (k == SDLK_UP) focus = (focus >= 10) ? focus - 4 : (focus >= 6 ? 0 : focus);
                    else if (k == SDLK_RETURN || k == SDLK_SPACE) activate = 1;
                } else {
                    Uint8 b = ev.gbutton.button;
                    if (b == SDL_GAMEPAD_BUTTON_EAST) running = 0;
                    else if (b == SDL_GAMEPAD_BUTTON_WEST) { cfg->xlink_safe = !cfg->xlink_safe; collection_config_save(cfg_path, cfg); }
                    else if (b == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) focus = (focus + 1) % 14;
                    else if (b == SDL_GAMEPAD_BUTTON_DPAD_LEFT) focus = (focus + 13) % 14;
                    else if (b == SDL_GAMEPAD_BUTTON_DPAD_DOWN) focus = (focus < 6) ? 6 : (focus < 10 ? focus + 4 : focus);
                    else if (b == SDL_GAMEPAD_BUTTON_DPAD_UP) focus = (focus >= 10) ? focus - 4 : (focus >= 6 ? 0 : focus);
                    else if (b == SDL_GAMEPAD_BUTTON_SOUTH) activate = 1;
                }

                if (activate) {
                    if (focus == 0 || focus == 3) {
                        int idx = focus / 3;
                        if (titles[idx].ready)
                            launch_and_wait(win, &pad, pad_label, sizeof(pad_label), root_dir, titles[idx].id, cfg_path, cfg,
                                            titles[idx].exe_path, titles[idx].game_dir, status_msg, sizeof(status_msg));
                        else
                            snprintf(status_msg, sizeof(status_msg), "%s executable or game files missing.", titles[idx].title);
                    } else if (focus == 1 || focus == 4) {
                        int idx = focus / 3;
                        if (titles[idx].has_launcher)
                            launch_and_wait(win, &pad, pad_label, sizeof(pad_label), root_dir, titles[idx].id, cfg_path, cfg,
                                            titles[idx].launcher_path, titles[idx].game_dir, status_msg, sizeof(status_msg));
                    } else if (focus == 2 || focus == 5) {
                        int idx = focus / 3;
                        if (idx == 0) cfg->ts2_unlock_all = !cfg->ts2_unlock_all;
                        else cfg->tsfp_unlock_all = !cfg->tsfp_unlock_all;
                        collection_config_save(cfg_path, cfg);
                        sync_all_title_confs(cfg);
                        snprintf(status_msg, sizeof(status_msg), "%s 100%% Test Profile %s.",
                                 titles[idx].title,
                                 (idx == 0 ? cfg->ts2_unlock_all : cfg->tsfp_unlock_all) ? "ON (isolated save)" : "OFF (normal save)");
                    } else {
                        apply_option(focus - 6, cfg, cfg_path);
                    }
                }
            }
        }

        Uint64 now = SDL_GetTicks();
        if (now >= next_pad_scan) {
            scan_hub_pad(&pad, pad_label, sizeof(pad_label));
            next_pad_scan = now + 500;
        }

        CollectionConfig eff;
        collection_effective_config(cfg, &eff);

        SDL_Surface *s = SDL_GetWindowSurface(win);
        if (s) {
            fill_rect(s, 0, 0, 960, 600, 16, 20, 30);
            fill_rect(s, 0, 0, 960, 76, 22, 28, 42);
            fill_rect(s, 0, 76, 960, 2, 48, 62, 92);
            draw_text(s, 36, 20, 2, "TIMESPLITTERS 2 & 3 COLLECTION", 238, 244, 255);
            draw_text(s, 36, 46, 1, "All-Xbox Unified Static Recompilation Hub", 145, 165, 200);

            if (eff.xlink_safe) {
                fill_rect(s, 650, 18, 274, 38, 74, 52, 16);
                stroke_rect(s, 650, 18, 274, 38, 2, 245, 178, 56);
                draw_text(s, 666, 30, 1, "XLINK-SAFE (60HZ RETAIL)", 255, 214, 120);
            } else {
                fill_rect(s, 650, 18, 274, 38, 16, 62, 66);
                stroke_rect(s, 650, 18, 274, 38, 2, 56, 214, 198);
                draw_text(s, 672, 30, 1, "MODERN / ULTIMATE EDITION", 130, 245, 232);
            }

            for (int i = 0; i < 2; i++) {
                int cx = (i == 0) ? 44 : 496;
                fill_rect(s, cx, 108, 420, 236, 24, 31, 46);
                stroke_rect(s, cx, 108, 420, 236, 2, 54, 70, 102);

                draw_text(s, cx + 22, 130, 2, titles[i].title, 240, 246, 255);
                draw_text(s, cx + 22, 160, 1, titles[i].subtitle, 150, 170, 205);

                if (titles[i].ready) {
                    fill_rect(s, cx + 22, 182, 92, 22, 22, 74, 48);
                    draw_text(s, cx + 34, 189, 1, "READY", 110, 240, 165);
                } else {
                    fill_rect(s, cx + 22, 182, 110, 22, 84, 28, 32);
                    draw_text(s, cx + 32, 189, 1, "MISSING", 255, 145, 145);
                }
                draw_text(s, cx + 126, 189, 1, "60Hz+Interp | 16:9 | SysLink", 135, 155, 190);

                int unlock_on = (i == 0) ? eff.ts2_unlock_all : eff.tsfp_unlock_all;
                int u_focus = (focus == i * 3 + 2) || pt_in(mx, my, btn_unlock[i]);
                fill_rect(s, btn_unlock[i].x, btn_unlock[i].y, btn_unlock[i].w, btn_unlock[i].h,
                          unlock_on ? (u_focus ? 30 : 22) : (u_focus ? 42 : 30),
                          unlock_on ? (u_focus ? 92 : 74) : (u_focus ? 50 : 38),
                          unlock_on ? (u_focus ? 86 : 70) : (u_focus ? 72 : 56));
                stroke_rect(s, btn_unlock[i].x, btn_unlock[i].y, btn_unlock[i].w, btn_unlock[i].h,
                            u_focus ? 2 : 1,
                            unlock_on ? 80 : 68, unlock_on ? 225 : 86, unlock_on ? 200 : 118);
                draw_text(s, btn_unlock[i].x + 14, btn_unlock[i].y + 12, 1,
                          unlock_on ? "100% TEST PROFILE: ON (ISOLATED SAVE)" : "100% TEST PROFILE: OFF (NORMAL SAVE)",
                          unlock_on ? 150 : 185, unlock_on ? 250 : 200, unlock_on ? 235 : 225);

                int p_focus = (focus == i * 3) || pt_in(mx, my, btn_play[i]);
                fill_rect(s, btn_play[i].x, btn_play[i].y, btn_play[i].w, btn_play[i].h,
                          titles[i].ready ? (p_focus ? 38 : 26) : 55,
                          titles[i].ready ? (p_focus ? 156 : 120) : 55,
                          titles[i].ready ? (p_focus ? 112 : 86) : 65);
                if (p_focus) stroke_rect(s, btn_play[i].x, btn_play[i].y, btn_play[i].w, btn_play[i].h, 2, 255, 255, 255);
                draw_text(s, btn_play[i].x + 62, btn_play[i].y + 14, 2, "PLAY", 255, 255, 255);

                int s_focus = (focus == i * 3 + 1) || pt_in(mx, my, btn_sett[i]);
                fill_rect(s, btn_sett[i].x, btn_sett[i].y, btn_sett[i].w, btn_sett[i].h,
                          s_focus ? 58 : 42, s_focus ? 72 : 52, s_focus ? 102 : 76);
                if (s_focus) stroke_rect(s, btn_sett[i].x, btn_sett[i].y, btn_sett[i].w, btn_sett[i].h, 2, 200, 220, 255);
                draw_text(s, btn_sett[i].x + 36, btn_sett[i].y + 18, 1, "SETTINGS", 225, 235, 250);
            }

            draw_text(s, 44, 366, 1, "SHARED COLLECTION SETTINGS (CLICK OR ENTER TO CYCLE)", 160, 180, 215);

            char labels[8][64];
            snprintf(labels[0], sizeof(labels[0]), "MODE: %s", eff.xlink_safe ? "XLINK-SAFE" : "MODERN");
            if (cfg->res_scale <= 0)
                snprintf(labels[1], sizeof(labels[1]), "RES: AUTO (%dx/%dp)", eff.res_scale, 480 * eff.res_scale);
            else
                snprintf(labels[1], sizeof(labels[1]), "RES: %dx (%dp)", eff.res_scale, 480 * eff.res_scale);
            snprintf(labels[2], sizeof(labels[2]), "WIDE: %s", eff.widescreen ? "16:9" : "4:3");
            snprintf(labels[3], sizeof(labels[3]), "INTERP: %dx (%dHz)", eff.interp_factor, 60 * eff.interp_factor);
            snprintf(labels[4], sizeof(labels[4]), "RESTORE: %s",
                     eff.xlink_safe ? "LOCKED" : (eff.enable_restorations ? "ON" : "OFF"));
            snprintf(labels[5], sizeof(labels[5]), "SYSLINK: %s", eff.syslink_mode);
            snprintf(labels[6], sizeof(labels[6]), "PAD API: %s", strcmp(eff.pad_api, "xinput") == 0 ? "XINPUT" : "SDL3");
            snprintf(labels[7], sizeof(labels[7]), "GAIN: %d%%", eff.audio_gain_pct);

            for (int i = 0; i < 8; i++) {
                int o_focus = (focus == 6 + i) || pt_in(mx, my, btn_opts[i]);
                fill_rect(s, btn_opts[i].x, btn_opts[i].y, btn_opts[i].w, btn_opts[i].h,
                          o_focus ? 42 : 28, o_focus ? 54 : 36, o_focus ? 80 : 54);
                stroke_rect(s, btn_opts[i].x, btn_opts[i].y, btn_opts[i].w, btn_opts[i].h,
                            o_focus ? 2 : 1, o_focus ? 180 : 60, o_focus ? 210 : 78, o_focus ? 255 : 112);
                draw_text(s, btn_opts[i].x + 14, btn_opts[i].y + 21, 1, labels[i], 232, 240, 252);
            }

            fill_rect(s, 0, 536, 960, 64, 12, 15, 22);
            draw_text(s, 36, 548, 1, status_msg, 185, 210, 245);
            draw_text(s, 540, 548, 1, pad_label, pad ? 110 : 210, pad ? 235 : 165, pad ? 160 : 120);
            draw_text(s, 36, 572, 1, "Controls: Mouse | Arrows+Enter | Tab: XLink-Safe | Gamepad A/X/B | Esc: Quit", 115, 132, 165);

            SDL_UpdateWindowSurface(win);
        }
        SDL_Delay(16);
    }

    if (pad) SDL_CloseGamepad(pad);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
