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
#endif

extern void xbe_entry_point(void);
static void tsfp_collection_entry_wrapper(void);

#define xbe_entry_point tsfp_collection_entry_wrapper
#include "main.c"
#undef xbe_entry_point

extern int recomp_config_bool(const char *env_name, const char *key, int fallback);
extern void recomp_config_set_title(uint32_t title_id);
extern void recomp_widescreen_set_title_profile(int mode, int own_2d, int proj_reg);

static void tsfp_collection_entry_wrapper(void)
{
    recomp_config_set_title(0x45410066u);
    recomp_widescreen_set_title_profile(1, 1, -1);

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
