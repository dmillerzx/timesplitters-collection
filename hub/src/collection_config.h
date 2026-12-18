#ifndef COLLECTION_CONFIG_H
#define COLLECTION_CONFIG_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CollectionConfig {
    int xlink_safe;          /* 1 = Retail XLink Kai safe mode, 0 = Modern/Collection mode */
    int sim_hz;              /* Simulation tick rate (forced to 60 in XLink-Safe mode) */
    int interp_factor;       /* Renderer frame interpolation (1=off, 2=120Hz, 3=180Hz, 4=240Hz) */
    int widescreen;          /* 1 = true 16:9+ widescreen, 0 = 4:3 */
    int res_scale;           /* Internal resolution scale (0 = Auto-native, 1..8 = manual) */
    int enable_restorations; /* 1 = enable Ultimate Edition cut-content restorations (forced 0 in XLink-Safe) */
    int audio_gain_pct;      /* Host master audio gain percent (50..200, default 100) */
    int mouse_look;          /* 1 = enable mouse look on PC (default 1), 0 = pad-only */
    int mouse_sensitivity;   /* Mouse look sensitivity (25..400, default 100) */
    int mouse_raw;           /* 1 = 4ms unsmoothed mouse look (default 1), 0 = 12ms smooth */
    int stick_curve_pct;     /* Radial stick curve exponent * 100 (100..300, default 125 -> 1.25) */
    int ts2_unlock_all;      /* 1 = enable TS2 100% Unlock-All test profile (isolated save dir) */
    int tsfp_unlock_all;     /* 1 = enable TSFP 100% Unlock-All test profile (isolated save dir) */
    int fov;                 /* 0 = game default, 45..120 degrees */
    int weapon_fov;          /* 0 = game default, 30..90 degrees */
    int widescreen_2d_side;  /* 1 = 16:9 side-anchored HUD + 4:3 scope, 0 = auto */
    char pad_api[16];        /* sdl | xinput */
    char syslink_mode[16];   /* off | host | join | udp */
    char syslink_host[128];  /* host IP or host:port for join/udp */
    char xbox_lan_key_path[512];
    char ts2_game_dir[512];
    char tsfp_game_dir[512];
} CollectionConfig;

/* Initialize config with safe defaults. */
void collection_config_defaults(CollectionConfig *cfg);

/* Compute internal resolution scale (1..6) matching a display height in pixels. */
int collection_native_res_scale(int display_height);

/* Compute effective runtime config: enforces XLink-Safe invariants (sim_hz=60, enable_restorations=0)
 * while preserving client-side enhancements (res_scale, widescreen, interp_factor). */
void collection_effective_config(const CollectionConfig *in, CollectionConfig *out);

/* Load/save portable collection.ini. Returns 1 on success, 0 on I/O failure. */
int collection_config_load(const char *path, CollectionConfig *cfg);
int collection_config_save(const char *path, const CollectionConfig *cfg);

/* Filesystem & dynamic repo/portable path helpers. */
int collection_file_exists(const char *path);
int collection_dir_exists(const char *path);
int collection_exe_dir(char *out, size_t out_sz);
int collection_find_root(const char *exe_dir, char *out, size_t out_sz);
void collection_resolve_title_paths(
    const char *root,
    const CollectionConfig *cfg,
    const char *title_id,
    char *exe_out, size_t exe_sz,
    char *launcher_out, size_t launcher_sz,
    char *game_dir_out, size_t game_sz);

/* Resolve DirectXbox-Recomp per-user config directory (RECOMP_USER_DIR or %APPDATA%/xboxrecomp). */
int collection_default_user_dir(char *out, size_t out_sz);

/* Write DirectXbox-Recomp per-title .conf (<user_dir>/titles/<TITLE_ID>.conf). */
int collection_write_title_conf(const char *user_dir, const CollectionConfig *eff_cfg, const char *title_id);

/* Seed <user_dir>/input_bindings.json from <root_dir>/configs/input_bindings_pc.json
 * if not already present (preserves user-customized bindings). Returns 1 on success/exists. */
int collection_seed_input_bindings(const char *root_dir, const char *user_dir);

/* Launch a title process synchronously with RECOMP_* env vars and .conf synced. */
int collection_launch_title(
    const char *root_dir,
    const char *title_id,
    const char *exe_path,
    const char *game_dir,
    const CollectionConfig *eff_cfg);

#ifdef __cplusplus
}
#endif

#endif /* COLLECTION_CONFIG_H */
