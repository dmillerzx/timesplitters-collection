#ifndef UWP_SPLIT_TITLE_H
#define UWP_SPLIT_TITLE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*uwp_recomp_func_t)(void);
typedef int (*uwp_title_main_fn)(int argc, char **argv);

/* Register an engine HLE slot (function pointer or variable) to be bound when
 * a packaged title DLL (ts2.dll / tsfp.dll) is loaded via LoadPackagedLibrary. */
void uwp_hle_split_note(const char *symbol, void *slot, int is_var);

/* Load a title DLL from the MSIX package (LoadPackagedLibrary under UWP,
 * LoadLibraryW on Desktop unit tests) and bind all registered slots + lookups. */
uwp_title_main_fn uwp_title_load(const wchar_t *dll_name);

/* Resolve a symbol from the currently loaded title DLL. */
void *uwp_title_symbol(const char *name);

/* Trampoline lookups forwarded to the loaded title DLL. */
uwp_recomp_func_t uwp_recomp_lookup(uint32_t xbox_va);
uwp_recomp_func_t uwp_recomp_lookup_manual(uint32_t xbox_va);

void uwp_title_unload(void);

#ifdef __cplusplus
}
#endif

#endif /* UWP_SPLIT_TITLE_H */
