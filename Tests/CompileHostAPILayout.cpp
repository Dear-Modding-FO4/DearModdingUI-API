#include <DearModdingUI/CUIAPI.h>

#include <cstdint>
#include <type_traits>

// What the baseline manifest cannot see; the host compiles this file too.
// A request is the major alone at minor 0, as every earlier major asked.
static_assert(DMUI_MAKE_ABI_VERSION(DMUI_ABI_MAJOR, 0) == DMUI_ABI_MAJOR);
// The export is the one entry point outside the manifest-guarded tables.
static_assert(std::is_same_v<
	decltype(&DMUI_GetAPI),
	const DMUI_HostAPI* (DMUI_CALL*)(uint32_t) noexcept>);
#if UINTPTR_MAX == UINT64_MAX
// The tables are slots with no padding, whatever the build's packing.
static_assert(sizeof(DMUI_HostAPI) == 16 + 32 * sizeof(void*));
static_assert(sizeof(DMUI_UIAPI) == 47 * sizeof(void*));
#endif
