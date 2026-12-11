#include "uwp_split_title.h"

#include <stdio.h>
#include <stdint.h>

#define TEST_CHECK(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "TEST_CHECK failed at line %d: %s\n", __LINE__, #cond); \
        return 1; \
    } \
} while (0)

static uint32_t g_test_var = 0;
static void (*g_test_fn)(void) = NULL;

int main(void)
{
    uwp_title_main_fn entry;
    uwp_recomp_func_t looked;
    int rc;

    uwp_hle_split_note("hle_var_test", &g_test_var, 1);
    uwp_hle_split_note("hle_fn_test", &g_test_fn, 0);

    entry = uwp_title_load(L"dummy_title.dll");
    TEST_CHECK(entry != NULL);
    TEST_CHECK(g_test_var == 0x4553000Au);
    TEST_CHECK(g_test_fn != NULL);

    looked = uwp_recomp_lookup(0x001CEF99u);
    TEST_CHECK(looked != NULL);
    TEST_CHECK(uwp_recomp_lookup(0xDEADBEEFu) == NULL);

    rc = entry(0, NULL);
    TEST_CHECK(rc == 42);

    uwp_title_unload();
    printf("uwp_split_title_test: all assertions passed.\n");
    return 0;
}
