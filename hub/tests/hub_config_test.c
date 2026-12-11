#include "collection_config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEST_CHECK(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "TEST_CHECK failed at line %d: %s\n", __LINE__, #cond); \
        return 1; \
    } \
} while (0)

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
    TEST_CHECK(collection_config_save(tmp_ini, &raw) == 1);
    TEST_CHECK(collection_config_load(tmp_ini, &loaded) == 1);
    remove(tmp_ini);
    TEST_CHECK(loaded.sim_hz == 120);
    TEST_CHECK(loaded.res_scale == 4);
    TEST_CHECK(loaded.audio_gain_pct == 150);
    TEST_CHECK(strcmp(loaded.pad_api, "xinput") == 0);
    TEST_CHECK(strcmp(loaded.syslink_mode, "udp") == 0);

    collection_effective_config(&loaded, &eff);
    TEST_CHECK(eff.sim_hz == 120);
    TEST_CHECK(eff.enable_restorations == 1);
    TEST_CHECK(eff.res_scale == 4);
    TEST_CHECK(eff.audio_gain_pct == 150);

    /* XLink-Safe Mode must force sim_hz=60 and enable_restorations=0 while
     * preserving client-side visual enhancements (4x res, widescreen, 2x interp). */
    loaded.xlink_safe = 1;
    loaded.res_scale = 99; /* verify clamping to 8 */
    loaded.audio_gain_pct = 999; /* verify clamping to 200 */
    collection_effective_config(&loaded, &eff);
    TEST_CHECK(eff.xlink_safe == 1);
    TEST_CHECK(eff.sim_hz == 60);
    TEST_CHECK(eff.enable_restorations == 0);
    TEST_CHECK(eff.res_scale == 8);
    TEST_CHECK(eff.audio_gain_pct == 200);
    TEST_CHECK(eff.widescreen == 1);
    TEST_CHECK(eff.interp_factor == 2);

    /* Verify per-title .conf generation for TS2 (XLink-Safe -> frame_cap = 60)
     * and TSFP (Modern -> frame_cap = adaptive). */
    {
        FILE *f;
        char buf[1024];
        size_t n;
        TEST_CHECK(collection_write_title_conf("hub_test_user", &eff, "ts2") == 1);
        f = fopen("hub_test_user/titles/4553000A.conf", "r");
        TEST_CHECK(f != NULL);
        n = fread(buf, 1, sizeof(buf) - 1, f);
        buf[n] = '\0';
        fclose(f);
        TEST_CHECK(strstr(buf, "frame_cap = 60") != NULL);
        TEST_CHECK(strstr(buf, "resolution_scale = 8") != NULL);
        TEST_CHECK(strstr(buf, "widescreen = 1") != NULL);
        TEST_CHECK(strstr(buf, "frame_interp = 2") != NULL);
        remove("hub_test_user/titles/4553000A.conf");

        loaded.xlink_safe = 0;
        collection_effective_config(&loaded, &eff);
        TEST_CHECK(collection_write_title_conf("hub_test_user", &eff, "tsfp") == 1);
        f = fopen("hub_test_user/titles/45410066.conf", "r");
        TEST_CHECK(f != NULL);
        n = fread(buf, 1, sizeof(buf) - 1, f);
        buf[n] = '\0';
        fclose(f);
        TEST_CHECK(strstr(buf, "frame_cap = adaptive") != NULL);
        remove("hub_test_user/titles/45410066.conf");
    }

    printf("hub_config_test: all assertions passed.\n");
    return 0;
}
