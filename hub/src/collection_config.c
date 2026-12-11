#include "collection_config.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

void collection_config_defaults(CollectionConfig *cfg)
{
    if (!cfg)
        return;
    memset(cfg, 0, sizeof(*cfg));
    cfg->xlink_safe = 0;
    cfg->sim_hz = 60;
    cfg->interp_factor = 2;
    cfg->widescreen = 1;
    cfg->res_scale = 2;
    cfg->enable_restorations = 1;
    copy_str(cfg->syslink_mode, sizeof(cfg->syslink_mode), "off");
    copy_str(cfg->ts2_game_dir, sizeof(cfg->ts2_game_dir), "private/games/ts2");
    copy_str(cfg->tsfp_game_dir, sizeof(cfg->tsfp_game_dir), "private/games/tsfp");
}

void collection_effective_config(const CollectionConfig *in, CollectionConfig *out)
{
    if (!in || !out)
        return;
    *out = *in;
    if (out->res_scale < 1) out->res_scale = 1;
    if (out->res_scale > 8) out->res_scale = 8;
    if (out->interp_factor < 1) out->interp_factor = 1;
    if (out->interp_factor > 4) out->interp_factor = 4;
    if (out->sim_hz < 30) out->sim_hz = 60;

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
    fprintf(f, "syslink_mode = %s\n", cfg->syslink_mode);
    fprintf(f, "syslink_host = %s\n", cfg->syslink_host);
    fprintf(f, "xbox_lan_key_path = %s\n", cfg->xbox_lan_key_path);
    fprintf(f, "ts2_game_dir = %s\n", cfg->ts2_game_dir);
    fprintf(f, "tsfp_game_dir = %s\n", cfg->tsfp_game_dir);
    fclose(f);
    return 1;
}
