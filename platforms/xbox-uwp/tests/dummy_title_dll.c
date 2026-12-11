#include <stdint.h>

#define EXPORT __declspec(dllexport)

static void mock_guest_fn(void) {}
static int g_main_called = 0;

EXPORT const uint32_t hle_var_test = 0x4553000Au;
static void (*const mock_fn_ptr)(void) = mock_guest_fn;
EXPORT void *const hle_fn_test = (void *)&mock_fn_ptr;

EXPORT void (*recomp_lookup(uint32_t xbox_va))(void)
{
    if (xbox_va == 0x001CEF99u)
        return mock_guest_fn;
    return 0;
}

EXPORT void (*recomp_lookup_manual(uint32_t xbox_va))(void)
{
    (void)xbox_va;
    return 0;
}

EXPORT int recomp_title_main(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    g_main_called = 1;
    return 42;
}
