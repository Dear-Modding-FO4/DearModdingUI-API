#include <DearModdingUI/CUIAPI.h>

_Static_assert(sizeof(DMUI_Vec2) == sizeof(float) * 2, "DMUI_Vec2 layout");
_Static_assert(sizeof(DMUI_LayoutCell) == 8, "DMUI_LayoutCell layout");
_Static_assert(sizeof(DMUI_Placement) == sizeof(float) * 4, "DMUI_Placement layout");
_Static_assert(sizeof(DMUI_NumericValue) == 8, "DMUI_NumericValue layout");
_Static_assert(sizeof(DMUI_DrawCommand) == 8, "DMUI_DrawCommand layout");
_Static_assert(DMUI_ABI_MAJOR == 3u, "ABI 3");

static DMUI_Result DMUI_CALL CompileImage(
	DMUI_ClientHandle client, DMUI_ImageHandle image,
	const DMUI_ImageDrawOptions* options, uint32_t* drawn)
{
	(void)client;
	(void)image;
	(void)options;
	*drawn = 0;
	return DMUI_RESULT_OK;
}

DMUI_UIImageFn CompileImagePointer(void)
{
	return &CompileImage;
}

// A C client fills a descriptor by naming its size first.
DMUI_ButtonDescriptor CompileButtonDescriptor(void)
{
	const DMUI_ButtonDescriptor button = {
		.structSize = sizeof(DMUI_ButtonDescriptor),
		.enabled = 1u,
		.label = "Apply",
		.icon = "floppy-disk"
	};
	return button;
}
