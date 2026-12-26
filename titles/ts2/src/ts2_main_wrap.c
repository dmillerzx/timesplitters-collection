/*
 * Collection entry wrapper for TimeSplitters 2 (Xbox).
 *
 * Sets the title ID for per-title config lookup and, when RECOMP_UNLOCK_ALL
 * or `unlock_all = 1` is enabled, activates the game's built-in master unlock
 * flags right before entering xbe_entry_point().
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
static void ts2_collection_entry_wrapper(void);

#define xbe_entry_point ts2_collection_entry_wrapper
#include "main.c"
#undef xbe_entry_point

extern int recomp_config_bool(const char *env_name, const char *key, int fallback);
extern void recomp_config_set_title(uint32_t title_id);
extern void recomp_widescreen_set_title_profile(int mode, int own_2d, int proj_reg);

static void ts2_collection_entry_wrapper(void)
{
    recomp_config_set_title(0x4553000Au);
    recomp_widescreen_set_title_profile(2, 0, 60);

    if (recomp_config_bool("RECOMP_RESTORATIONS", "restorations", 0)) {
        if (recomp_config_bool("RECOMP_XLINK_SAFE", "xlink_safe", 0)) {
            fprintf(stderr,
                    "[COLLECTION] XLink-Safe Mode active: bypassing xlink_safe=false restorations\n");
            fflush(stderr);
        } else {
#ifdef TS2_REGION_PAL
            const uint32_t slot_va = 0x002BBC20u;
#else
            const uint32_t slot_va = 0x002BB800u;
#endif
            uint8_t *base = (uint8_t *)g_xbox_mem_offset;
            uint32_t *slot = (uint32_t *)(base + slot_va);
            if (slot[0] == 92u && slot[3] == 0u) {
                slot[3] = 1u;
                fprintf(stderr,
                        "[COLLECTION] TS2 Restoration enabled: The Consultant (slot 126, chr 92) unlocked at 0x%08X\n",
                        slot_va);
                fflush(stderr);
            }
        }
    }

    if (recomp_config_bool("RECOMP_UNLOCK_ALL", "unlock_all", 0)) {
#ifdef TS2_REGION_PAL
        const uint32_t master_va = 0x0035F668u;
        const uint32_t overrides_va = 0x0035F66Cu;
#else
        const uint32_t master_va = 0x0035F228u;
        const uint32_t overrides_va = 0x0035F22Cu;
#endif
        uint8_t *base = (uint8_t *)g_xbox_mem_offset;
        *(volatile uint32_t *)(base + master_va) = 1u;
        memset(base + overrides_va, 1, 8);
        fprintf(stderr,
                "[COLLECTION] TS2 100%% Unlock-All enabled (0x%08X=1, 0x%08X[0..7]=1)\n",
                master_va, overrides_va);
        fflush(stderr);
    }

    xbe_entry_point();
}
