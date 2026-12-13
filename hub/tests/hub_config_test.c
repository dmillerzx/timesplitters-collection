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
    TEST_CHECK(raw.mouse_look == 1);
    TEST_CHECK(raw.mouse_sensitivity == 100);
    TEST_CHECK(raw.mouse_raw == 1);
    TEST_CHECK(raw.stick_curve_pct == 125);
    raw.xlink_safe = 0;
    raw.sim_hz = 120;
    raw.interp_factor = 2;
    raw.res_scale = 4;
    raw.widescreen = 1;
    raw.enable_restorations = 1;
    raw.audio_gain_pct = 150;
    raw.mouse_look = 0;
    raw.mouse_sensitivity = 175;
    raw.mouse_raw = 0;
    raw.stick_curve_pct = 180;
    raw.ts2_unlock_all = 1;
    raw.tsfp_unlock_all = 0;
    snprintf(raw.pad_api, sizeof(raw.pad_api), "%s", "xinput");
    snprintf(raw.syslink_mode, sizeof(raw.syslink_mode), "%s", "udp");

    /* Save/load round-trip */
    TEST_CHECK(collection_config_save(tmp_ini, &raw) == 1);
    TEST_CHECK(collection_config_load(tmp_ini, &loaded) == 1);
    remove(tmp_ini);
    TEST_CHECK(loaded.sim_hz == 120);
    TEST_CHECK(loaded.res_scale == 4);
    TEST_CHECK(loaded.audio_gain_pct == 150);
    TEST_CHECK(loaded.mouse_look == 0);
    TEST_CHECK(loaded.mouse_sensitivity == 175);
    TEST_CHECK(loaded.mouse_raw == 0);
    TEST_CHECK(loaded.stick_curve_pct == 180);
    TEST_CHECK(loaded.ts2_unlock_all == 1);
    TEST_CHECK(loaded.tsfp_unlock_all == 0);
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
    loaded.mouse_sensitivity = 999; /* verify clamping to 400 */
    loaded.stick_curve_pct = 999; /* verify clamping to 300 */
    collection_effective_config(&loaded, &eff);
    TEST_CHECK(eff.xlink_safe == 1);
    TEST_CHECK(eff.sim_hz == 60);
    TEST_CHECK(eff.enable_restorations == 0);
    TEST_CHECK(eff.res_scale == 8);
    TEST_CHECK(eff.audio_gain_pct == 200);
    TEST_CHECK(eff.mouse_sensitivity == 400);
    TEST_CHECK(eff.stick_curve_pct == 300);
    TEST_CHECK(eff.widescreen == 1);
    TEST_CHECK(eff.interp_factor == 2);

    /* Verify default user dir resolution */
    {
        char udir[1024];
        TEST_CHECK(collection_default_user_dir(udir, sizeof(udir)) == 1);
        TEST_CHECK(udir[0] != '\0');
    }

    /* Verify per-title .conf generation for TS2 (XLink-Safe -> frame_cap = adaptive, unlock_all = 1)
     * and TSFP (Modern -> frame_cap = adaptive, unlock_all = 0), AND verify pre-existing
     * launcher keys (fps_overlay, fullscreen, mouse_look, syslink_port) are preserved. */
    {
        FILE *f;
        char buf[2048];
        size_t n;
        TEST_CHECK(collection_write_title_conf("hub_test_user", &eff, "ts2") == 1);
        /* Seed pre-existing launcher keys, then rewrite via Hub */
        f = fopen("hub_test_user/titles/4553000A.conf", "a");
        TEST_CHECK(f != NULL);
        fprintf(f, "fps_overlay = 1\nfullscreen = 1\nmouse_look = 1\nsyslink_port = 27611\n");
        fclose(f);
        TEST_CHECK(collection_write_title_conf("hub_test_user", &eff, "ts2") == 1);
        f = fopen("hub_test_user/titles/4553000A.conf", "r");
        TEST_CHECK(f != NULL);
        n = fread(buf, 1, sizeof(buf) - 1, f);
        buf[n] = '\0';
        fclose(f);
        TEST_CHECK(strstr(buf, "frame_cap = adaptive") != NULL);
        TEST_CHECK(strstr(buf, "resolution_scale = 8") != NULL);
        TEST_CHECK(strstr(buf, "widescreen = 1") != NULL);
        TEST_CHECK(strstr(buf, "frame_interp = 2") != NULL);
        TEST_CHECK(strstr(buf, "unlock_all = 1") != NULL);
        TEST_CHECK(strstr(buf, "restorations = 0") != NULL);
        TEST_CHECK(strstr(buf, "fps_overlay = 1") != NULL);
        TEST_CHECK(strstr(buf, "fullscreen = 1") != NULL);
        TEST_CHECK(strstr(buf, "mouse_look = 0") != NULL);
        TEST_CHECK(strstr(buf, "mouse_sensitivity = 400") != NULL);
        TEST_CHECK(strstr(buf, "mouse_raw = 0") != NULL);
        TEST_CHECK(strstr(buf, "stick_curve = 3.00") != NULL);
        TEST_CHECK(strstr(buf, "syslink_port = 27611") != NULL);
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
        TEST_CHECK(strstr(buf, "unlock_all = 0") != NULL);
        TEST_CHECK(strstr(buf, "restorations = 1") != NULL);
        remove("hub_test_user/titles/45410066.conf");
    }

    /* Auto-native resolution scaling (0 = Auto -> ceil(height/480) clamped 1..6) */
    TEST_CHECK(collection_native_res_scale(720) == 2);
    TEST_CHECK(collection_native_res_scale(1080) == 3);
    TEST_CHECK(collection_native_res_scale(1440) == 3);
    TEST_CHECK(collection_native_res_scale(2160) == 5);
    raw.res_scale = 0;
    collection_effective_config(&raw, &eff);
    TEST_CHECK(eff.res_scale >= 1 && eff.res_scale <= 6);

    /* Verify input_bindings.json seeding (creates when missing, preserves when present) */
    {
        char root_dir[1024];
        char exe_dir[1024];
        FILE *f;
        char buf[256];
        size_t n;
        if (collection_exe_dir(exe_dir, sizeof(exe_dir)) &&
            collection_find_root(exe_dir, root_dir, sizeof(root_dir))) {
            remove("hub_test_user/input_bindings.json");
            TEST_CHECK(collection_seed_input_bindings(root_dir, "hub_test_user") == 1);
            TEST_CHECK(collection_file_exists("hub_test_user/input_bindings.json") == 1);
            f = fopen("hub_test_user/input_bindings.json", "wb");
            TEST_CHECK(f != NULL);
            fprintf(f, "{\"custom\":true}\n");
            fclose(f);
            TEST_CHECK(collection_seed_input_bindings(root_dir, "hub_test_user") == 1);
            f = fopen("hub_test_user/input_bindings.json", "rb");
            TEST_CHECK(f != NULL);
            n = fread(buf, 1, sizeof(buf) - 1, f);
            buf[n] = '\0';
            fclose(f);
            TEST_CHECK(strstr(buf, "\"custom\":true") != NULL);
            remove("hub_test_user/input_bindings.json");
        }
    }

    printf("hub_config_test: all assertions passed.\n");
    return 0;
}
