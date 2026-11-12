#include <DearModdingUI/CUIAPI.h>

// The contract compiles as C, which agrees on the types passed by value.
_Static_assert(sizeof(DMUI_Vec2) == sizeof(float) * 2, "DMUI_Vec2 layout");
_Static_assert(sizeof(DMUI_LayoutCell) == 8, "DMUI_LayoutCell layout");
_Static_assert(sizeof(DMUI_Placement) == sizeof(float) * 4, "DMUI_Placement layout");
_Static_assert(sizeof(DMUI_NumericValue) == 8, "DMUI_NumericValue layout");
_Static_assert(sizeof(DMUI_DrawCommand) == 8, "DMUI_DrawCommand layout");
