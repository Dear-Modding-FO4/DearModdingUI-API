#pragma once

// Generated from schema/ui-contract.json; do not edit.

#include <DearModdingUI/API.h>

// The UI table. Rules for every call in it:
// - Call it only on the render thread, from inside the calling client's own
//   DMUI_PageDrawCallback. Anywhere else returns DMUI_RESULT_WRONG_THREAD.
// - Every begin that gets past that check opens a scope and needs its end,
//   whether it reports visible, not visible, or an error. beginField is ended
//   by endField; every other begin by end() with the matching kind. Scopes
//   close innermost first. The host closes any left open when the callback
//   returns and reports the page once; the page keeps running.
// - Inside a scope that reported not visible, every call still succeeds and
//   draws nothing: a control reports its input value with changed and completed
//   zero, and a begin reports not visible. So skipping the scope's contents
//   only saves work.
// - A control result holds the value after this frame's edit. Where it has
//   them, changed is set on a frame the value differs from the input, and
//   completed on the frame an edit ends.
// - While the page is filtered by search or "changed only", or a reveal is
//   pending, beginSection, beginPanel, beginLayout, and beginTable report
//   visible whatever their state, and the host hides what does not match.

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

// Opens a hand-written row and draws its label; the client then draws the row's
// controls. visible is zero for a row the filter hides.
typedef DMUI_Result (DMUI_CALL *DMUI_UIBeginFieldFn)(
	DMUI_ClientHandle client,
	const DMUI_FieldDescriptor* field,
	uint32_t* visible) DMUI_NOEXCEPT;
// Sets the message shown with the open field. The last call wins.
typedef DMUI_Result (DMUI_CALL *DMUI_UISetFieldFeedbackFn)(
	DMUI_ClientHandle client,
	const DMUI_FieldFeedback* feedback) DMUI_NOEXCEPT;
// Closes the open field. resetPressed is set on the frame the player presses
// the row's Reset, which shows when the field began CHANGED; the client then
// writes its default.
typedef DMUI_Result (DMUI_CALL *DMUI_UIEndFieldFn)(
	DMUI_ClientHandle client,
	uint32_t* resetPressed) DMUI_NOEXCEPT;
// Draws the whole row for a declared field and edits value in place. value
// points at the type DMUI_FieldKind names for the field's kind, and valueSize
// is its size in bytes. options may be null. FIELD_NOT_FOUND for an id that was
// not declared; DUPLICATE_FIELD when this container already placed it.
typedef DMUI_Result (DMUI_CALL *DMUI_UIFieldFn)(
	DMUI_ClientHandle client,
	const char* id,
	void* value,
	uint32_t valueSize,
	const DMUI_FieldOptions* options,
	DMUI_FieldResult* result) DMUI_NOEXCEPT;
// Opens a section and draws its header. visible is zero while it is collapsed.
typedef DMUI_Result (DMUI_CALL *DMUI_UIBeginSectionFn)(
	DMUI_ClientHandle client,
	const DMUI_SectionDescriptor* section,
	uint32_t* visible) DMUI_NOEXCEPT;
// A checkbox.
typedef DMUI_Result (DMUI_CALL *DMUI_UIToggleFn)(
	DMUI_ClientHandle client,
	const DMUI_ToggleDescriptor* toggle,
	DMUI_ToggleResult* result) DMUI_NOEXCEPT;
// A slider, drag, or typed input for one number.
typedef DMUI_Result (DMUI_CALL *DMUI_UINumericFn)(
	DMUI_ClientHandle client,
	const DMUI_NumericDescriptor* numeric,
	DMUI_NumericResult* result) DMUI_NOEXCEPT;
// Picks one of several options, as a dropdown, a row of buttons, or a list.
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
// Edits buffer in place. options may be null. state is required and is
// rewritten.
typedef DMUI_Result (DMUI_CALL *DMUI_UITextInputFn)(
	DMUI_ClientHandle client,
	const char* id,
	DMUI_TextBuffer* buffer,
	const DMUI_TextInputOptions* options,
	DMUI_TextInputState* state) DMUI_NOEXCEPT;
// pressed is set on the frame the button is activated.
typedef DMUI_Result (DMUI_CALL *DMUI_UIButtonFn)(
	DMUI_ClientHandle client,
	const DMUI_ButtonDescriptor* button,
	uint32_t* pressed) DMUI_NOEXCEPT;
// Draws text as written; nothing in it is a format. spans may be null with a
// zero spanCount, and options may be null.
typedef DMUI_Result (DMUI_CALL *DMUI_UITextFn)(
	DMUI_ClientHandle client,
	const char* text,
	size_t textLength,
	const DMUI_TextSpan* spans,
	uint32_t spanCount,
	const DMUI_TextOptions* options) DMUI_NOEXCEPT;
// A row the player can click, drawn highlighted while selected is set. It never
// changes selected itself. options may be null.
typedef DMUI_Result (DMUI_CALL *DMUI_UISelectableFn)(
	DMUI_ClientHandle client,
	const char* label,
	uint32_t selected,
	const DMUI_SelectableOptions* options,
	uint32_t* pressed) DMUI_NOEXCEPT;
// fraction runs from 0 to 1. options may be null.
typedef DMUI_Result (DMUI_CALL *DMUI_UIProgressBarFn)(
	DMUI_ClientHandle client,
	float fraction,
	const DMUI_ProgressBarOptions* options) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UISpinnerFn)(
	DMUI_ClientHandle client,
	const DMUI_SpinnerDescriptor* spinner) DMUI_NOEXCEPT;
// options may be null. drawn is zero, without an error, while the image is
// LOADING, FAILED, or INVALIDATED.
typedef DMUI_Result (DMUI_CALL *DMUI_UIImageFn)(
	DMUI_ClientHandle client,
	DMUI_ImageHandle image,
	const DMUI_ImageDrawOptions* options,
	uint32_t* drawn) DMUI_NOEXCEPT;
// id is never drawn.
typedef DMUI_Result (DMUI_CALL *DMUI_UIPlotFn)(
	DMUI_ClientHandle client,
	const char* id,
	const DMUI_PlotDescriptor* plot) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UISeparatorFn)(
	DMUI_ClientHandle client) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UISpacingFn)(
	DMUI_ClientHandle client) DMUI_NOEXCEPT;
// state is required; see DMUI_TextViewState.
typedef DMUI_Result (DMUI_CALL *DMUI_UITextViewFn)(
	DMUI_ClientHandle client,
	const DMUI_TextViewDescriptor* view,
	DMUI_TextViewState* state) DMUI_NOEXCEPT;
// Buttons that share the width. A zero count draws nothing.
typedef DMUI_Result (DMUI_CALL *DMUI_UILinkRowFn)(
	DMUI_ClientHandle client,
	const char* id,
	const DMUI_LinkDescriptor* links,
	uint32_t count) DMUI_NOEXCEPT;
// A zero count draws nothing.
typedef DMUI_Result (DMUI_CALL *DMUI_UIFaqFn)(
	DMUI_ClientHandle client,
	const char* id,
	const DMUI_FaqEntry* entries,
	uint32_t count) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIBeginPanelFn)(
	DMUI_ClientHandle client,
	const DMUI_PanelDescriptor* panel,
	uint32_t* visible) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UIBeginLayoutFn)(
	DMUI_ClientHandle client,
	const DMUI_LayoutDescriptor* layout,
	uint32_t* visible) DMUI_NOEXCEPT;
// result is required and says which rows to draw.
typedef DMUI_Result (DMUI_CALL *DMUI_UIBeginTableFn)(
	DMUI_ClientHandle client,
	const DMUI_TableDescriptor* table,
	DMUI_TableResult* result,
	uint32_t* visible) DMUI_NOEXCEPT;
// Moves to the next cell of the innermost layout or table; call it before each
// cell's content. options may be null.
typedef DMUI_Result (DMUI_CALL *DMUI_UINextCellFn)(
	DMUI_ClientHandle client,
	const DMUI_CellOptions* options) DMUI_NOEXCEPT;
// With null options or a null placement, visible is set only while the last
// piece drawn is hovered or focused long enough to show a tooltip. With a
// placement, the tooltip shows at once and takes no focus.
typedef DMUI_Result (DMUI_CALL *DMUI_UIBeginTooltipFn)(
	DMUI_ClientHandle client,
	const DMUI_TooltipOptions* options,
	uint32_t* visible) DMUI_NOEXCEPT;
// A floating window shown while *open is nonzero; open is required. The host
// writes zero to it when the player dismisses the popup, and on the first call
// after the host closed the popup itself on a page change or menu close. The
// contents of an open popup are not filtered.
typedef DMUI_Result (DMUI_CALL *DMUI_UIBeginPopupFn)(
	DMUI_ClientHandle client,
	const DMUI_PopupDescriptor* popup,
	uint32_t* open,
	uint32_t* visible) DMUI_NOEXCEPT;
// Greys out and blocks everything up to end(DISABLED). A zero opens a scope
// that changes nothing, so a condition can be passed as is; it never re-enables
// inside an outer disabled scope.
typedef DMUI_Result (DMUI_CALL *DMUI_UIBeginDisabledFn)(
	DMUI_ClientHandle client,
	uint32_t disabled) DMUI_NOEXCEPT;
// Scopes the ids of everything up to end(ID), so the same id may repeat in a
// loop. bytes is any length bytes that tell the iterations apart.
typedef DMUI_Result (DMUI_CALL *DMUI_UIPushIDFn)(
	DMUI_ClientHandle client,
	const void* bytes,
	size_t length) DMUI_NOEXCEPT;
// Applies up to end(FONT).
typedef DMUI_Result (DMUI_CALL *DMUI_UIPushFontFn)(
	DMUI_ClientHandle client,
	DMUI_FontRole role) DMUI_NOEXCEPT;
// Asks about the last piece drawn. options may be null.
typedef DMUI_Result (DMUI_CALL *DMUI_UIIsHoveredFn)(
	DMUI_ClientHandle client,
	const DMUI_HoverOptions* options,
	uint32_t* hovered) DMUI_NOEXCEPT;
// Makes the last piece drawn the one focused when its window opens.
typedef DMUI_Result (DMUI_CALL *DMUI_UISetDefaultFocusFn)(
	DMUI_ClientHandle client) DMUI_NOEXCEPT;
// pressed is set on the frame chord is pressed while this page takes keyboard
// input. Nothing is registered and nothing is saved.
typedef DMUI_Result (DMUI_CALL *DMUI_UIShortcutFn)(
	DMUI_ClientHandle client,
	const char* chord,
	DMUI_UIShortcutFlags flags,
	uint32_t* pressed) DMUI_NOEXCEPT;
// textLength bytes; no terminator is needed.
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
// size is in pixels, in the current font. wrapWidth is in pixels; zero or less
// does not wrap.
typedef DMUI_Result (DMUI_CALL *DMUI_UIMeasureTextFn)(
	DMUI_ClientHandle client,
	const char* text,
	size_t textLength,
	float wrapWidth,
	DMUI_Vec2* size) DMUI_NOEXCEPT;
// Reserves the box and reports input on it; draw into the result's rectangle
// with draw().
typedef DMUI_Result (DMUI_CALL *DMUI_UICanvasFn)(
	DMUI_ClientHandle client,
	const DMUI_CanvasDescriptor* canvas,
	DMUI_CanvasResult* result) DMUI_NOEXCEPT;
// commands is byteCount bytes of DMUI_Draw* commands on an 8-byte boundary, at
// most DMUI_DRAW_MAX_BYTES. WINDOW draws in the current window and is clipped
// to it; FOREGROUND and BACKGROUND draw over and under everything on screen.
// The whole buffer is checked before anything draws, and every clip pushed in a
// call is popped in it.
typedef DMUI_Result (DMUI_CALL *DMUI_UIDrawFn)(
	DMUI_ClientHandle client,
	DMUI_DrawTarget target,
	const void* commands,
	size_t byteCount) DMUI_NOEXCEPT;
// Closes the innermost open scope, which must be of kind; UNBALANCED_SCOPE
// otherwise.
typedef DMUI_Result (DMUI_CALL *DMUI_UIEndFn)(
	DMUI_ClientHandle client,
	DMUI_UIScopeKind kind) DMUI_NOEXCEPT;
// The raw Dear ImGui hatch; see DMUI_ImGuiRequest. IMGUI_MISMATCH when the
// builds differ, and the host then tells the player.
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
