#include "collection_config.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    CollectionConfig raw;
    CollectionConfig loaded;
    CollectionConfig eff;
    const char *tmp_ini = "hub_config_test_tmp.ini";

    collection_config_defaults(&raw);
    raw.xlink_safe = 0;
    raw.sim_hz = 120;
    raw.interp_factor = 2;
    raw.res_scale = 4;
    raw.widescreen = 1;
    raw.enable_restorations = 1;
    raw.audio_gain_pct = 150;
    snprintf(raw.pad_api, sizeof(raw.pad_api), "%s", "xinput");
    snprintf(raw.syslink_mode, sizeof(raw.syslink_mode), "%s", "udp");

    /* Save/load round-trip */
    assert(collection_config_save(tmp_ini, &raw) == 1);
    assert(collection_config_load(tmp_ini, &loaded) == 1);
    remove(tmp_ini);
    assert(loaded.sim_hz == 120);
    assert(loaded.res_scale == 4);
    assert(loaded.audio_gain_pct == 150);
    assert(strcmp(loaded.pad_api, "xinput") == 0);
    assert(strcmp(loaded.syslink_mode, "udp") == 0);

    collection_effective_config(&loaded, &eff);
    assert(eff.sim_hz == 120);
    assert(eff.enable_restorations == 1);
    assert(eff.res_scale == 4);
    assert(eff.audio_gain_pct == 150);

    /* XLink-Safe Mode must force sim_hz=60 and enable_restorations=0 while
     * preserving client-side visual enhancements (4x res, widescreen, 2x interp). */
    loaded.xlink_safe = 1;
    loaded.res_scale = 99; /* verify clamping to 8 */
    loaded.audio_gain_pct = 999; /* verify clamping to 200 */
    collection_effective_config(&loaded, &eff);
    assert(eff.xlink_safe == 1);
    assert(eff.sim_hz == 60);
    assert(eff.enable_restorations == 0);
    assert(eff.res_scale == 8);
    assert(eff.audio_gain_pct == 200);
    assert(eff.widescreen == 1);
    assert(eff.interp_factor == 2);

    printf("hub_config_test: all assertions passed.\n");
    return 0;
}
