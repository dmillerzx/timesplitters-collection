#include "collection_config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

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

static int launch_child(const char *exe_path)
{
#ifdef _WIN32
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
#else
    char cmd[1024];
    snprintf(cmd, sizeof(cmd), "\"%s\"", exe_path);
    return system(cmd);
#endif
}

static void print_usage(void)
{
    printf("TimeSplitters 2 & 3 Collection Hub\n");
    printf("Usage:\n");
    printf("  ts_collection_hub --check [--config path]\n");
    printf("  ts_collection_hub --launch <ts2|tsfp> [--xlink-safe | --modern] [--config path]\n");
}

int main(int argc, char **argv)
{
    const char *cfg_path = "collection.ini";
    const char *launch_target = NULL;
    int check_only = 0;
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
            print_usage();
            return 0;
        }
    }

    if (!collection_config_load(cfg_path, &raw_cfg)) {
        collection_config_defaults(&raw_cfg);
    }
    if (force_xlink != -1) {
        raw_cfg.xlink_safe = force_xlink;
    }
    collection_effective_config(&raw_cfg, &eff_cfg);

    if (check_only || !launch_target) {
        printf("Collection Hub Config Check:\n");
        printf("  Mode:          %s\n", eff_cfg.xlink_safe ? "XLink-Safe (Retail System Link)" : "Modern / Ultimate");
        printf("  Sim Hz:        %d\n", eff_cfg.sim_hz);
        printf("  Interp Factor: %dx\n", eff_cfg.interp_factor);
        printf("  Res Scale:     %dx\n", eff_cfg.res_scale);
        printf("  Widescreen:    %s\n", eff_cfg.widescreen ? "on" : "off");
        printf("  Restorations:  %s\n", eff_cfg.enable_restorations ? "enabled" : "disabled");
        printf("  SysLink:       %s\n", eff_cfg.syslink_mode);
        return 0;
    }

    if (strcmp(launch_target, "ts2") == 0) {
        set_env_var("RECOMP_GAME_DIR", eff_cfg.ts2_game_dir);
    } else if (strcmp(launch_target, "tsfp") == 0) {
        set_env_var("RECOMP_GAME_DIR", eff_cfg.tsfp_game_dir);
    } else {
        fprintf(stderr, "error: unknown launch target '%s' (expected ts2 or tsfp)\n", launch_target);
        return 1;
    }

    if (strcmp(eff_cfg.syslink_mode, "off") != 0) {
        set_env_var("RECOMP_SYSLINK", eff_cfg.syslink_mode);
        set_env_var("RECOMP_SYSLINK_HOST", eff_cfg.syslink_host);
    }

    if (strcmp(launch_target, "ts2") == 0) {
#ifdef _WIN32
        return launch_child("build/ts2/Release/ts2_recomp.exe");
#else
        return launch_child("build/ts2/Release/ts2_recomp");
#endif
    } else {
#ifdef _WIN32
        return launch_child("build/tsfp/Release/tsfp_recomp.exe");
#else
        return launch_child("build/tsfp/Release/tsfp_recomp");
#endif
    }
}
