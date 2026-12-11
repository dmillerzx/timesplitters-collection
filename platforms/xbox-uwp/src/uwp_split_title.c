#include "uwp_split_title.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>

typedef struct UwpSplitSlot {
    const char *symbol;
    void       *slot;
    int         is_var;
} UwpSplitSlot;

#define UWP_MAX_SLOTS 1024
static UwpSplitSlot g_slots[UWP_MAX_SLOTS];
static int          g_slot_count = 0;

static HMODULE g_title_mod = NULL;
static uwp_recomp_func_t (*g_lookup)(uint32_t) = NULL;
static uwp_recomp_func_t (*g_lookup_manual)(uint32_t) = NULL;

void uwp_hle_split_note(const char *symbol, void *slot, int is_var)
{
    int i;
    if (!symbol || !slot)
        return;
    for (i = 0; i < g_slot_count; i++) {
        if (g_slots[i].slot == slot)
            return;
    }
    if (g_slot_count < UWP_MAX_SLOTS) {
        g_slots[g_slot_count].symbol = symbol;
        g_slots[g_slot_count].slot = slot;
        g_slots[g_slot_count].is_var = is_var;
        g_slot_count++;
    }
}

void *uwp_title_symbol(const char *name)
{
    if (!g_title_mod || !name)
        return NULL;
    return (void *)GetProcAddress(g_title_mod, name);
}

uwp_recomp_func_t uwp_recomp_lookup(uint32_t xbox_va)
{
    return g_lookup ? g_lookup(xbox_va) : NULL;
}

uwp_recomp_func_t uwp_recomp_lookup_manual(uint32_t xbox_va)
{
    return g_lookup_manual ? g_lookup_manual(xbox_va) : NULL;
}

uwp_title_main_fn uwp_title_load(const wchar_t *dll_name)
{
    HMODULE h;
    int i, bound = 0, missing = 0;
    uwp_title_main_fn title_main;

    if (!dll_name)
        return NULL;
    if (g_title_mod)
        uwp_title_unload();

#if defined(WINAPI_FAMILY) && (WINAPI_FAMILY == WINAPI_FAMILY_APP)
    h = LoadPackagedLibrary(dll_name, 0);
#else
    h = LoadLibraryW(dll_name);
#endif
    if (!h) {
        fprintf(stderr, "[UWP-TITLE] failed to load %ls (err=%lu)\n", dll_name, GetLastError());
        return NULL;
    }

    g_title_mod = h;
    for (i = 0; i < g_slot_count; i++) {
        FARPROC def = GetProcAddress(h, g_slots[i].symbol);
        if (!def || (void *)def == g_slots[i].slot) {
            missing++;
            continue;
        }
        if (g_slots[i].is_var)
            *(uint32_t *)g_slots[i].slot = *(const uint32_t *)(const void *)def;
        else
            *(void **)g_slots[i].slot = *(void *const *)(const void *)def;
        bound++;
    }

    g_lookup = (uwp_recomp_func_t (*)(uint32_t))GetProcAddress(h, "recomp_lookup");
    g_lookup_manual = (uwp_recomp_func_t (*)(uint32_t))GetProcAddress(h, "recomp_lookup_manual");
    title_main = (uwp_title_main_fn)GetProcAddress(h, "recomp_title_main");

    fprintf(stderr, "[UWP-TITLE] %ls: %d/%d slots bound (%d omitted), lookup=%s, main=%s\n",
            dll_name, bound, g_slot_count, missing,
            g_lookup ? "ok" : "MISSING", title_main ? "ok" : "MISSING");
    return (g_lookup && title_main) ? title_main : NULL;
}

void uwp_title_unload(void)
{
    if (g_title_mod) {
        FreeLibrary(g_title_mod);
        g_title_mod = NULL;
    }
    g_lookup = NULL;
    g_lookup_manual = NULL;
}
