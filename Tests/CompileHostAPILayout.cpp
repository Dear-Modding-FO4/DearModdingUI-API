#include <DearModdingUI/CUIAPI.h>

#include <cstddef>
#include <cstdint>
#include <type_traits>

// Compiler-checked table layout for ABI 3; the host compiles this file too.
static_assert(DMUI_ABI_MAJOR == 3);
// A request is the major alone at minor 0, as every earlier major asked.
static_assert(DMUI_MAKE_ABI_VERSION(3, 0) == 3u);
static_assert(DMUI_ABI_VERSION_MINOR(DMUI_ABI_VERSION) == DMUI_ABI_MINOR);
// The export is the one entry point outside the manifest-guarded tables.
static_assert(std::is_same_v<
	decltype(&DMUI_GetAPI),
	const DMUI_HostAPI* (DMUI_CALL*)(uint32_t) noexcept>);
#if UINTPTR_MAX == UINT64_MAX
static_assert(offsetof(DMUI_HostAPI, abiMajor) == 0);
static_assert(offsetof(DMUI_HostAPI, ui) == 8);
static_assert(offsetof(DMUI_HostAPI, registerClient) == 16);
static_assert(offsetof(DMUI_HostAPI, declareFields) == 80);
static_assert(offsetof(DMUI_HostAPI, attachSwapChain) == 272);
static_assert(sizeof(DMUI_HostAPI) == 16 + 33 * sizeof(void*));
static_assert(offsetof(DMUI_UIAPI, beginField) == 0);
static_assert(offsetof(DMUI_UIAPI, acquireImGui) == 46 * sizeof(void*));
static_assert(sizeof(DMUI_UIAPI) == 47 * sizeof(void*));

// The by-value types, which can never change.
static_assert(sizeof(DMUI_Vec2) == 8);
static_assert(sizeof(DMUI_LayoutCell) == 8);
static_assert(sizeof(DMUI_Placement) == 16);
static_assert(sizeof(DMUI_NumericValue) == 8);
static_assert(sizeof(DMUI_DrawCommand) == 8);

// A sized struct leads with its size, and 3.0's fields keep their offsets.
static_assert(offsetof(DMUI_ClientDescriptor, structSize) == 0);
static_assert(offsetof(DMUI_ClientDescriptor, id) == 8);
static_assert(sizeof(DMUI_ClientDescriptor) == 72);
static_assert(offsetof(DMUI_FieldDeclaration, acceptedMinimum) == 80);
static_assert(sizeof(DMUI_FieldDeclaration) == 96);
static_assert(offsetof(DMUI_NumericDescriptor, value) == 40);
static_assert(sizeof(DMUI_NumericDescriptor) == 88);
static_assert(offsetof(DMUI_TextSpan, userId) == 48);
static_assert(sizeof(DMUI_TextSpan) == 56);
static_assert(sizeof(DMUI_PointerState) == 48);

// Draw commands sit on 8-byte boundaries and lead with the shared header.
static_assert(offsetof(DMUI_DrawLine, command) == 0);
static_assert(sizeof(DMUI_DrawLine) == 32);
static_assert(sizeof(DMUI_DrawPath) == 24);
static_assert(sizeof(DMUI_DrawText) == 28);
static_assert(alignof(DMUI_DrawImage) == 8);
static_assert(sizeof(DMUI_DrawImage) == 56);
#endif
