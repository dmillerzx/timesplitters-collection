/*
 * Collection entry wrapper for TimeSplitters: Future Perfect (Xbox).
 *
 * Sets the title ID for per-title config lookup and, when RECOMP_UNLOCK_ALL
 * or `unlock_all = 1` is enabled, activates Free Radical's built-in
 * "UNLOCK FEATURES: 1" master flag (0x0075AEF4) right before xbe_entry_point().
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
__declspec(dllexport) unsigned long NvOptimusEnablement = 0x00000001;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
__declspec(dllexport) uint32_t recomp_title_abi_version(void) { return 1u; }
#else
__attribute__((visibility("default"))) uint32_t recomp_title_abi_version(void) { return 1u; }
#endif

extern void xbe_entry_point(void);
static void tsfp_collection_entry_wrapper(void);

#define xbe_entry_point tsfp_collection_entry_wrapper
#include "main.c"
#undef xbe_entry_point

extern int recomp_config_bool(const char *env_name, const char *key, int fallback);
extern void recomp_config_set_title(uint32_t title_id);
extern void recomp_widescreen_set_title_profile(int mode, int own_2d, int proj_reg);
extern double recomp_fov(void);
extern double recomp_weapon_fov(void);
extern void xbox_D3D8SetFrameCallback(void (*fn)(void));

/* World & weapon FOV hook adapted from lmplied/TSFPRecomp (GPL-3.0). */
static void tsfp_frame_fov_hook(void)
{
    double user_fov = recomp_fov();
    double user_wfov = recomp_weapon_fov();
    uint8_t *base;
    uint32_t pl;
    uint32_t cam;
    float game_fov = 60.0f;
    double view;
    double weapon;

    if (user_fov <= 0.0 && user_wfov <= 0.0)
        return;

    base = (uint8_t *)g_xbox_mem_offset;
    if (!base)
        return;

    pl = *(volatile uint32_t *)(base + 0x007B0C7Cu);
    if (pl < 0x00010000u || pl >= 0x03FFFF00u)
        return;

    cam = *(volatile uint32_t *)(base + pl + 8u);
    if (cam < 0x00010000u || cam >= 0x03FFF000u)
        return;

    {
        volatile float *fov_ptr = (volatile float *)(base + cam + 0x388u);
        float cur = *fov_ptr;
        if (cur >= 45.0f && cur <= 120.0f) {
            game_fov = cur;
            if (user_fov > 0.0)
                *fov_ptr = (float)user_fov;
        } else {
            return; /* Leave sniper zoom and non-standard camera states untouched */
        }
    }

    view = (user_fov > 0.0) ? user_fov : (double)game_fov;
    weapon = (user_wfov > 0.0) ? user_wfov : 45.0;
    if (view > 0.0)
        *(volatile float *)(base + 0x0047E298u) = (float)(weapon / 45.0 / view);
}

static void tsfp_collection_entry_wrapper(void)
{
    recomp_config_set_title(0x45410066u);
    recomp_widescreen_set_title_profile(1, 1, -1);
    xbox_D3D8SetFrameCallback(tsfp_frame_fov_hook);

    if (recomp_config_bool("RECOMP_UNLOCK_ALL", "unlock_all", 0)) {
        const uint32_t master_va = 0x0075AEF4u;
        uint8_t *base = (uint8_t *)g_xbox_mem_offset;
        *(volatile uint32_t *)(base + master_va) = 1u;
        fprintf(stderr,
                "[COLLECTION] TSFP 100%% Unlock-All enabled (0x%08X=1)\n",
                master_va);
        fflush(stderr);
    }

    xbe_entry_point();
}
