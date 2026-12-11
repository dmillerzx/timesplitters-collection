#include "collection_config.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    CollectionConfig raw;
    CollectionConfig eff;

    collection_config_defaults(&raw);
    raw.xlink_safe = 0;
    raw.sim_hz = 120;
    raw.interp_factor = 2;
    raw.res_scale = 4;
    raw.widescreen = 1;
    raw.enable_restorations = 1;

    collection_effective_config(&raw, &eff);
    assert(eff.sim_hz == 120);
    assert(eff.enable_restorations == 1);
    assert(eff.res_scale == 4);

    /* XLink-Safe Mode must force sim_hz=60 and enable_restorations=0 while
     * preserving client-side visual enhancements (4x res, widescreen, 2x interp). */
    raw.xlink_safe = 1;
    collection_effective_config(&raw, &eff);
    assert(eff.xlink_safe == 1);
    assert(eff.sim_hz == 60);
    assert(eff.enable_restorations == 0);
    assert(eff.res_scale == 4);
    assert(eff.widescreen == 1);
    assert(eff.interp_factor == 2);

    printf("hub_config_test: all assertions passed.\n");
    return 0;
}
