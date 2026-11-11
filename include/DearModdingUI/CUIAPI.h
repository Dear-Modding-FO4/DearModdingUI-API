#pragma once

// Generated from schema/ui-contract.json; do not edit.

#include <DearModdingUI/API.h>

typedef uint32_t DMUI_DrawTarget;
#define DMUI_DRAW_TARGET_NONE 0u
#define DMUI_DRAW_TARGET_WINDOW 1u
#define DMUI_DRAW_TARGET_FOREGROUND 2u
#define DMUI_DRAW_TARGET_BACKGROUND 3u

typedef uint32_t DMUI_UIScopeKind;
#define DMUI_UI_SCOPE_KIND_NONE 0u
#define DMUI_UI_SCOPE_KIND_SECTION 1u
#define DMUI_UI_SCOPE_KIND_PANEL 2u
#define DMUI_UI_SCOPE_KIND_LAYOUT 3u
#define DMUI_UI_SCOPE_KIND_TABLE 4u
#define DMUI_UI_SCOPE_KIND_DISABLED 5u
#define DMUI_UI_SCOPE_KIND_FONT 6u
#define DMUI_UI_SCOPE_KIND_ID 7u
#define DMUI_UI_SCOPE_KIND_POPUP 8u
#define DMUI_UI_SCOPE_KIND_TOOLTIP 9u

typedef uint32_t DMUI_UIShortcutFlags;
#define DMUI_UI_SHORTCUT_FLAGS_NONE 0u
#define DMUI_UI_SHORTCUT_FLAGS_REPEAT 1u

typedef DMUI_Result (DMUI_CALL *DMUI_UIBeginFieldFn)(
	DMUI_ClientHandle client,
	const DMUI_FieldDescriptor* field,
	uint32_t* visible) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UISetFieldFeedbackFn)(
	DMUI_ClientHandle client,
	const DMUI_FieldFeedback* feedback) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIEndFieldFn)(
	DMUI_ClientHandle client,
	uint32_t* resetPressed) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIFieldFn)(
	DMUI_ClientHandle client,
	const char* id,
	void* value,
	uint32_t valueSize,
	const DMUI_FieldOptions* options,
	DMUI_FieldResult* result) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIBeginSectionFn)(
	DMUI_ClientHandle client,
	const DMUI_SectionDescriptor* section,
	uint32_t* visible) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIToggleFn)(
	DMUI_ClientHandle client,
	const DMUI_ToggleDescriptor* toggle,
	DMUI_ToggleResult* result) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UINumericFn)(
	DMUI_ClientHandle client,
	const DMUI_NumericDescriptor* numeric,
	DMUI_NumericResult* result) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIChoiceFn)(
	DMUI_ClientHandle client,
	const DMUI_ChoiceDescriptor* choice,
	DMUI_ChoiceResult* result) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIColorEditFn)(
	DMUI_ClientHandle client,
	const DMUI_ColorEditDescriptor* color,
	DMUI_ColorEditResult* result) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIKeyCaptureFn)(
	DMUI_ClientHandle client,
	const DMUI_KeyCaptureDescriptor* capture,
	DMUI_KeyCaptureResult* result) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIVectorFn)(
	DMUI_ClientHandle client,
	const DMUI_VectorDescriptor* vector,
	DMUI_VectorResult* result) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIStringListFn)(
	DMUI_ClientHandle client,
	const DMUI_StringListDescriptor* list,
	DMUI_StringListResult* result) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UITextInputFn)(
	DMUI_ClientHandle client,
	const char* id,
	DMUI_TextBuffer* buffer,
	const DMUI_TextInputOptions* options,
	DMUI_TextInputState* state) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIButtonFn)(
	DMUI_ClientHandle client,
	const DMUI_ButtonDescriptor* button,
	uint32_t* pressed) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UITextFn)(
	DMUI_ClientHandle client,
	const char* text,
	size_t textLength,
	const DMUI_TextSpan* spans,
	uint32_t spanCount,
	const DMUI_TextOptions* options) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UISelectableFn)(
	DMUI_ClientHandle client,
	const char* label,
	uint32_t selected,
	const DMUI_SelectableOptions* options,
	uint32_t* pressed) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIProgressBarFn)(
	DMUI_ClientHandle client,
	float fraction,
	const DMUI_ProgressBarOptions* options) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UISpinnerFn)(
	DMUI_ClientHandle client,
	const DMUI_SpinnerDescriptor* spinner) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIImageFn)(
	DMUI_ClientHandle client,
	DMUI_ImageHandle image,
	const DMUI_ImageDrawOptions* options,
	uint32_t* drawn) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIPlotFn)(
	DMUI_ClientHandle client,
	const char* id,
	const DMUI_PlotDescriptor* plot) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UISeparatorFn)(
	DMUI_ClientHandle client) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UISpacingFn)(
	DMUI_ClientHandle client) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UITextViewFn)(
	DMUI_ClientHandle client,
	const DMUI_TextViewDescriptor* view,
	DMUI_TextViewState* state) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UILinkRowFn)(
	DMUI_ClientHandle client,
	const char* id,
	const DMUI_LinkDescriptor* links,
	size_t count) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIFaqFn)(
	DMUI_ClientHandle client,
	const char* id,
	const DMUI_FaqEntry* entries,
	size_t count) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIBeginPanelFn)(
	DMUI_ClientHandle client,
	const DMUI_PanelDescriptor* panel,
	uint32_t* visible) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIBeginLayoutFn)(
	DMUI_ClientHandle client,
	const DMUI_LayoutDescriptor* layout,
	uint32_t* visible) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIBeginTableFn)(
	DMUI_ClientHandle client,
	const DMUI_TableDescriptor* table,
	DMUI_TableResult* result,
	uint32_t* visible) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UINextCellFn)(
	DMUI_ClientHandle client,
	const DMUI_CellOptions* options) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIBeginTooltipFn)(
	DMUI_ClientHandle client,
	const DMUI_TooltipOptions* options,
	uint32_t* visible) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIBeginPopupFn)(
	DMUI_ClientHandle client,
	const DMUI_PopupDescriptor* popup,
	uint32_t* open,
	uint32_t* visible) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIBeginDisabledFn)(
	DMUI_ClientHandle client,
	uint32_t disabled) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIPushIDFn)(
	DMUI_ClientHandle client,
	const void* bytes,
	size_t length) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIPushFontFn)(
	DMUI_ClientHandle client,
	DMUI_FontRole role) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIIsHoveredFn)(
	DMUI_ClientHandle client,
	const DMUI_HoverOptions* options,
	uint32_t* hovered) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UISetDefaultFocusFn)(
	DMUI_ClientHandle client) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIShortcutFn)(
	DMUI_ClientHandle client,
	const char* chord,
	DMUI_UIShortcutFlags flags,
	uint32_t* pressed) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UISetClipboardTextFn)(
	DMUI_ClientHandle client,
	const char* text,
	size_t textLength) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIGetStyleMetricsFn)(
	DMUI_ClientHandle client,
	DMUI_StyleMetrics* metrics) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIGetThemeTokensFn)(
	DMUI_ClientHandle client,
	DMUI_ThemeTokens* tokens) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIGetPointerStateFn)(
	DMUI_ClientHandle client,
	DMUI_PointerState* state) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIGetTimeFn)(
	DMUI_ClientHandle client,
	DMUI_TimeInfo* time) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIMeasureTextFn)(
	DMUI_ClientHandle client,
	const char* text,
	size_t textLength,
	float wrapWidth,
	DMUI_Vec2* size) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UICanvasFn)(
	DMUI_ClientHandle client,
	const DMUI_CanvasDescriptor* canvas,
	DMUI_CanvasResult* result) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIDrawFn)(
	DMUI_ClientHandle client,
	DMUI_DrawTarget target,
	const void* commands,
	size_t byteCount) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIEndFn)(
	DMUI_ClientHandle client,
	DMUI_UIScopeKind kind) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIAcquireImGuiFn)(
	DMUI_ClientHandle client,
	const DMUI_ImGuiRequest* request,
	DMUI_ImGuiAccess* access) DMUI_NOEXCEPT;

typedef struct DMUI_UIAPI
{
	DMUI_UIBeginFieldFn beginField;
	DMUI_UISetFieldFeedbackFn setFieldFeedback;
	DMUI_UIEndFieldFn endField;
	DMUI_UIFieldFn field;
	DMUI_UIBeginSectionFn beginSection;
	DMUI_UIToggleFn toggle;
	DMUI_UINumericFn numeric;
	DMUI_UIChoiceFn choice;
	DMUI_UIColorEditFn colorEdit;
	DMUI_UIKeyCaptureFn keyCapture;
	DMUI_UIVectorFn vector;
	DMUI_UIStringListFn stringList;
	DMUI_UITextInputFn textInput;
	DMUI_UIButtonFn button;
	DMUI_UITextFn text;
	DMUI_UISelectableFn selectable;
	DMUI_UIProgressBarFn progressBar;
	DMUI_UISpinnerFn spinner;
	DMUI_UIImageFn image;
	DMUI_UIPlotFn plot;
	DMUI_UISeparatorFn separator;
	DMUI_UISpacingFn spacing;
	DMUI_UITextViewFn textView;
	DMUI_UILinkRowFn linkRow;
	DMUI_UIFaqFn faq;
	DMUI_UIBeginPanelFn beginPanel;
	DMUI_UIBeginLayoutFn beginLayout;
	DMUI_UIBeginTableFn beginTable;
	DMUI_UINextCellFn nextCell;
	DMUI_UIBeginTooltipFn beginTooltip;
	DMUI_UIBeginPopupFn beginPopup;
	DMUI_UIBeginDisabledFn beginDisabled;
	DMUI_UIPushIDFn pushID;
	DMUI_UIPushFontFn pushFont;
	DMUI_UIIsHoveredFn isHovered;
	DMUI_UISetDefaultFocusFn setDefaultFocus;
	DMUI_UIShortcutFn shortcut;
	DMUI_UISetClipboardTextFn setClipboardText;
	DMUI_UIGetStyleMetricsFn getStyleMetrics;
	DMUI_UIGetThemeTokensFn getThemeTokens;
	DMUI_UIGetPointerStateFn getPointerState;
	DMUI_UIGetTimeFn getTime;
	DMUI_UIMeasureTextFn measureText;
	DMUI_UICanvasFn canvas;
	DMUI_UIDrawFn draw;
	DMUI_UIEndFn end;
	DMUI_UIAcquireImGuiFn acquireImGui;
} DMUI_UIAPI;
