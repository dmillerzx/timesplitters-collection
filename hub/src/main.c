#include "collection_config.h"
#include "hub_ui.h"

#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

static void attach_cli_console(void)
{
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != NULL && hOut != INVALID_HANDLE_VALUE && GetFileType(hOut) != FILE_TYPE_UNKNOWN)
        return; /* already redirected or attached */
    if (AttachConsole(ATTACH_PARENT_PROCESS)) {
        freopen("CONOUT$", "w", stdout);
        freopen("CONOUT$", "w", stderr);
    }
#endif
}

static void print_usage(void)
{
    printf("TimeSplitters 2 & 3 Collection Hub\n");
    printf("Usage:\n");
    printf("  ts_collection_hub                      (opens graphical Hub UI)\n");
    printf("  ts_collection_hub --check [--config path]\n");
    printf("  ts_collection_hub --launch <ts2|tsfp> [--xlink-safe | --modern] [--config path]\n");
}

int main(int argc, char **argv)
{
    char exe_dir[1024];
    char root_dir[1024];
    char default_cfg[1024];
    const char *cfg_path = NULL;
    const char *launch_target = NULL;
    int check_only = 0;
    int show_help = 0;
    int force_xlink = -1;
    CollectionConfig raw_cfg;
    CollectionConfig eff_cfg;
    int i;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--check") == 0) {
            check_only = 1;
        } else if (strcmp(argv[i], "--xlink-safe") == 0) {
            force_xlink = 1;
        } else if (strcmp(argv[i], "--modern") == 0) {
            force_xlink = 0;
        } else if (strcmp(argv[i], "--config") == 0 && i + 1 < argc) {
            cfg_path = argv[++i];
        } else if (strcmp(argv[i], "--launch") == 0 && i + 1 < argc) {
            launch_target = argv[++i];
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            show_help = 1;
        }
    }

    if (check_only || show_help || launch_target) {
        attach_cli_console();
    }

    if (show_help) {
        print_usage();
        return 0;
    }

    collection_exe_dir(exe_dir, sizeof(exe_dir));
    collection_find_root(exe_dir, root_dir, sizeof(root_dir));
    snprintf(default_cfg, sizeof(default_cfg), "%s/collection.ini", root_dir);
    if (!cfg_path)
        cfg_path = default_cfg;

    if (!collection_config_load(cfg_path, &raw_cfg)) {
        collection_config_defaults(&raw_cfg);
    }
    if (force_xlink != -1) {
        raw_cfg.xlink_safe = force_xlink;
    }
    collection_effective_config(&raw_cfg, &eff_cfg);

    if (check_only) {
        char ts2_exe[1024], ts2_lch[1024], ts2_game[1024];
        char tsfp_exe[1024], tsfp_lch[1024], tsfp_game[1024];
        collection_resolve_title_paths(root_dir, &eff_cfg, "ts2",
                                       ts2_exe, sizeof(ts2_exe), ts2_lch, sizeof(ts2_lch), ts2_game, sizeof(ts2_game));
        collection_resolve_title_paths(root_dir, &eff_cfg, "tsfp",
                                       tsfp_exe, sizeof(tsfp_exe), tsfp_lch, sizeof(tsfp_lch), tsfp_game, sizeof(tsfp_game));
        printf("Collection Hub Config Check:\n");
        printf("  Root:          %s\n", root_dir);
        printf("  Mode:          %s\n", eff_cfg.xlink_safe ? "XLink-Safe (Retail System Link)" : "Modern / Ultimate");
        printf("  Sim Hz:        %d\n", eff_cfg.sim_hz);
        printf("  Interp Factor: %dx\n", eff_cfg.interp_factor);
        printf("  Res Scale:     %dx\n", eff_cfg.res_scale);
        printf("  Widescreen:    %s\n", eff_cfg.widescreen ? "on" : "off");
        printf("  Restorations:  %s\n", eff_cfg.enable_restorations ? "enabled" : "disabled");
        printf("  SysLink:       %s\n", eff_cfg.syslink_mode);
        printf("  TS2 Ready:     %s (%s)\n",
               (collection_file_exists(ts2_exe) && collection_dir_exists(ts2_game)) ? "YES" : "NO", ts2_exe);
        printf("  TSFP Ready:    %s (%s)\n",
               (collection_file_exists(tsfp_exe) && collection_dir_exists(tsfp_game)) ? "YES" : "NO", tsfp_exe);
        return 0;
    }

    if (launch_target) {
        char exe_path[1024], lch_path[1024], game_dir[1024];
        if (strcmp(launch_target, "ts2") != 0 && strcmp(launch_target, "tsfp") != 0) {
            fprintf(stderr, "error: unknown launch target '%s' (expected ts2 or tsfp)\n", launch_target);
            return 1;
        }
        collection_resolve_title_paths(root_dir, &eff_cfg, launch_target,
                                       exe_path, sizeof(exe_path), lch_path, sizeof(lch_path), game_dir, sizeof(game_dir));
        return collection_launch_title(root_dir, launch_target, exe_path, game_dir, &eff_cfg);
    }

    return hub_ui_run(root_dir, cfg_path, &raw_cfg);
}
