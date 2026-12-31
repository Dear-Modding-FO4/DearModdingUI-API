#pragma once

#include <stddef.h>
#include <stdint.h>

#if defined(__cplusplus)
#define DMUI_EXTERN_C extern "C"
#define DMUI_NOEXCEPT noexcept
#else
#define DMUI_EXTERN_C extern
#define DMUI_NOEXCEPT
#endif

#if defined(_MSC_VER)
#define DMUI_CALL __cdecl
#else
#define DMUI_CALL
#endif

#if defined(_WIN32) && defined(DMUI_HOST_EXPORTS)
#define DMUI_EXPORT DMUI_EXTERN_C __declspec(dllexport)
#else
#define DMUI_EXPORT DMUI_EXTERN_C
#endif

#define DMUI_MAKE_VERSION(major, minor) ((((uint32_t)(major)) << 16u) | ((uint32_t)(minor)))
#define DMUI_VERSION_MAJOR(version) ((uint32_t)(version) >> 16u)
#define DMUI_VERSION_MINOR(version) ((uint32_t)(version) & 0xFFFFu)

#define DMUI_ABI_MAJOR 3u
#define DMUI_ABI_MINOR 1u
// Major in the low half, as every earlier major asked, so any client can be
// answered.
#define DMUI_MAKE_ABI_VERSION(major, minor) ((((uint32_t)(major)) & 0xFFFFu) | (((uint32_t)(minor)) << 16u))
#define DMUI_ABI_VERSION_MAJOR(version) ((uint32_t)(version) & 0xFFFFu)
#define DMUI_ABI_VERSION_MINOR(version) ((uint32_t)(version) >> 16u)
#define DMUI_ABI_VERSION DMUI_MAKE_ABI_VERSION(DMUI_ABI_MAJOR, DMUI_ABI_MINOR)

// How to read this header
//
// A comment states only what a declaration cannot: what zero or null means, who
// owns a pointer and for how long, a unit or a limit, the thread, and the
// results special to that call. No comment means none of those apply. The rules
// shared by everything are here, once.
//
// Results. Every call returns DMUI_Result. Any call may return INVALID_ARGUMENT
// (a null pointer, a zero handle, a value out of range), INVALID_DESCRIPTOR (a
// string that is missing, too long, or malformed), CLIENT_NOT_FOUND,
// RESOURCE_EXHAUSTED, or the result for a host that is not ready
// (HOST_NOT_INITIALIZED, HOST_NOT_READY, BACKEND_FAILED). A call's comment
// lists only the others.
//
// Structs. A struct starts with structSize, set to its sizeof by whoever
// allocates it: the client for what it passes in and for results it receives,
// the host for what it hands to a callback. The other side reads and writes
// only the bytes inside that size and never changes it, so a minor may append
// fields. A host zeroes the result bytes it does not know. An array of structs
// is walked by its first element's structSize. Four types and the draw commands
// have no structSize and never change, wherever they appear: DMUI_Vec2,
// DMUI_LayoutCell, DMUI_Placement, and DMUI_NumericValue.
//
// Strings. UTF-8, NUL-terminated unless a length is passed, and borrowed for
// the call unless marked copied. Null and empty mean the same. The host keeps
// callbacks and userData as given, so they must stay valid.
//
// Ids. An id is required, not empty, and unique among its siblings.
//
// Booleans. A uint32_t that is zero for false and anything else for true.
//
// Sizes. A size the client gives is in units. One unit is the body font's
// height at the current scale, whatever font is pushed. Pixels appear in
// drawing, in positions and rectangles the host reports, in a DMUI_Placement,
// which takes those positions, and where DMUI_OVERLAY_MEASURE_PIXELS asks.
//
// Times. Seconds.
//
// Text limits. Bytes, without the terminator. Only a buffer's capacity counts
// the terminator. Unless a rule below or a field says otherwise, an id is at
// most 256 bytes, help and search words 16384, and any other text 1024.
//
// Colors. Packed 0xRRGGBBAA.
//
// Look options. An unknown presentation, align, tone, or style draws as the
// default. An unknown kind or flag bit is INVALID_ARGUMENT.
//
// Translation. The host translates a whole-string "$key" in any text it draws,
// from the calling client's translation files and then its own, and draws the
// text as passed when neither has it. Text that is data stays as passed: text
// view and text input contents, and string list items. Byte limits count the
// key. One span over a whole key styles its whole translation; other spans on a
// key are dropped.
//
// Icons. An icon is a name ("gear"). Null or empty lets the host pick one from
// the title, "none" draws no icon, and an unknown name falls back to the pick.
//
// Registered text. An id a client registers is at most 128 bytes of letters,
// digits, '.', '_', and '-'. A display name is at most 256 bytes, a summary or
// tooltip 1024, and an icon name 128, with no control character but tab.
//
// Registration. It is open from plugin load until the game has loaded its data,
// after every kGameDataReady handler. A call marked "registration only" returns
// REGISTRATION_CLOSED after that. Actions are the exception: they register and
// unregister at any time.
// Nothing else registered can be removed. The host puts a registration or a
// field declaration it refuses on its diagnostics, under the id it refused.
//
// Threads. Every callback in this header runs on the render thread. The UI
// table (CUIAPI.h) is callable only inside a DMUI_PageDrawCallback. Each host
// call states its thread: "any thread", or "host callback", meaning from inside
// any callback in this header. A call made anywhere else returns WRONG_THREAD.

// ---- Results ----

// Treat a value this header does not name as a failure.
typedef uint32_t DMUI_Result;

#define DMUI_RESULT_OK 0u
// The call needs a newer minor than the host has.
#define DMUI_RESULT_UNSUPPORTED_ABI 1u
#define DMUI_RESULT_INVALID_ARGUMENT 2u
#define DMUI_RESULT_INVALID_DESCRIPTOR 4u
#define DMUI_RESULT_DUPLICATE_CLIENT_ID 6u
#define DMUI_RESULT_DUPLICATE_PAGE_ID 7u
#define DMUI_RESULT_REGISTRATION_CLOSED 8u
#define DMUI_RESULT_HOST_DISABLED 9u
#define DMUI_RESULT_HOST_NOT_INITIALIZED 10u
#define DMUI_RESULT_HOST_NOT_READY 11u
#define DMUI_RESULT_BACKEND_FAILED 12u
#define DMUI_RESULT_RESOURCE_EXHAUSTED 13u
#define DMUI_RESULT_CLIENT_NOT_FOUND 14u
#define DMUI_RESULT_PAGE_NOT_FOUND 15u
#define DMUI_RESULT_INVALID_PAGE_KIND 16u
#define DMUI_RESULT_NO_FRAME_DEMAND 17u
#define DMUI_RESULT_CALLBACK_FAILED 18u
#define DMUI_RESULT_DUPLICATE_ACTION_ID 22u
#define DMUI_RESULT_ACTION_NOT_FOUND 23u
#define DMUI_RESULT_MALFORMED_ACTION_ID 24u
#define DMUI_RESULT_UNKNOWN_CHORD 25u
#define DMUI_RESULT_WRONG_THREAD 26u
// A scope was ended out of order, with the wrong kind, or left open.
#define DMUI_RESULT_UNBALANCED_SCOPE 27u
#define DMUI_RESULT_UNSUPPORTED_RESOURCE 30u
#define DMUI_RESULT_STALE_HANDLE 31u
#define DMUI_RESULT_BUSY 32u
#define DMUI_RESULT_BUFFER_TOO_SMALL 33u
// requestDialog: the menu is not open.
#define DMUI_RESULT_NOT_VISIBLE 34u
#define DMUI_RESULT_STALE_SUBMISSION 35u
#define DMUI_RESULT_DUPLICATE_CATEGORY_ID 37u
#define DMUI_RESULT_CATEGORY_NOT_FOUND 38u
#define DMUI_RESULT_EXTERNAL_OPEN_FAILED 39u
#define DMUI_RESULT_EXTERNAL_RESOLUTION_FAILED 40u
#define DMUI_RESULT_EXTERNAL_RESOLUTION_UNSUPPORTED 41u
#define DMUI_RESULT_FILE_NOT_FOUND 42u
#define DMUI_RESULT_ACCESS_DENIED 43u
#define DMUI_RESULT_IMAGE_TOO_LARGE 44u
#define DMUI_RESULT_IMAGE_DECODE_FAILED 45u
#define DMUI_RESULT_IMAGE_DEVICE_FAILED 46u
#define DMUI_RESULT_TEXT_NOT_FOUND 47u
// field() named an id the client never declared.
#define DMUI_RESULT_FIELD_NOT_FOUND 48u
// A declaration list repeats an id, or one container places a field twice.
#define DMUI_RESULT_DUPLICATE_FIELD 49u
// acquireImGui: the client's Dear ImGui build is not the host's.
#define DMUI_RESULT_IMGUI_MISMATCH 50u

static inline const char* DMUI_ResultToString(DMUI_Result result) DMUI_NOEXCEPT
{
	switch (result)
	{
	case DMUI_RESULT_OK:
		return "OK";
	case DMUI_RESULT_UNSUPPORTED_ABI:
		return "UNSUPPORTED_ABI";
	case DMUI_RESULT_INVALID_ARGUMENT:
		return "INVALID_ARGUMENT";
	case DMUI_RESULT_INVALID_DESCRIPTOR:
		return "INVALID_DESCRIPTOR";
	case DMUI_RESULT_DUPLICATE_CLIENT_ID:
		return "DUPLICATE_CLIENT_ID";
	case DMUI_RESULT_DUPLICATE_PAGE_ID:
		return "DUPLICATE_PAGE_ID";
	case DMUI_RESULT_REGISTRATION_CLOSED:
		return "REGISTRATION_CLOSED";
	case DMUI_RESULT_HOST_DISABLED:
		return "HOST_DISABLED";
	case DMUI_RESULT_HOST_NOT_INITIALIZED:
		return "HOST_NOT_INITIALIZED";
	case DMUI_RESULT_HOST_NOT_READY:
		return "HOST_NOT_READY";
	case DMUI_RESULT_BACKEND_FAILED:
		return "BACKEND_FAILED";
	case DMUI_RESULT_RESOURCE_EXHAUSTED:
		return "RESOURCE_EXHAUSTED";
	case DMUI_RESULT_CLIENT_NOT_FOUND:
		return "CLIENT_NOT_FOUND";
	case DMUI_RESULT_PAGE_NOT_FOUND:
		return "PAGE_NOT_FOUND";
	case DMUI_RESULT_INVALID_PAGE_KIND:
		return "INVALID_PAGE_KIND";
	case DMUI_RESULT_NO_FRAME_DEMAND:
		return "NO_FRAME_DEMAND";
	case DMUI_RESULT_CALLBACK_FAILED:
		return "CALLBACK_FAILED";
	case DMUI_RESULT_DUPLICATE_ACTION_ID:
		return "DUPLICATE_ACTION_ID";
	case DMUI_RESULT_ACTION_NOT_FOUND:
		return "ACTION_NOT_FOUND";
	case DMUI_RESULT_MALFORMED_ACTION_ID:
		return "MALFORMED_ACTION_ID";
	case DMUI_RESULT_UNKNOWN_CHORD:
		return "UNKNOWN_CHORD";
	case DMUI_RESULT_WRONG_THREAD:
		return "WRONG_THREAD";
	case DMUI_RESULT_UNBALANCED_SCOPE:
		return "UNBALANCED_SCOPE";
	case DMUI_RESULT_UNSUPPORTED_RESOURCE:
		return "UNSUPPORTED_RESOURCE";
	case DMUI_RESULT_STALE_HANDLE:
		return "STALE_HANDLE";
	case DMUI_RESULT_BUSY:
		return "BUSY";
	case DMUI_RESULT_BUFFER_TOO_SMALL:
		return "BUFFER_TOO_SMALL";
	case DMUI_RESULT_NOT_VISIBLE:
		return "NOT_VISIBLE";
	case DMUI_RESULT_STALE_SUBMISSION:
		return "STALE_SUBMISSION";
	case DMUI_RESULT_DUPLICATE_CATEGORY_ID:
		return "DUPLICATE_CATEGORY_ID";
	case DMUI_RESULT_CATEGORY_NOT_FOUND:
		return "CATEGORY_NOT_FOUND";
	case DMUI_RESULT_EXTERNAL_OPEN_FAILED:
		return "EXTERNAL_OPEN_FAILED";
	case DMUI_RESULT_EXTERNAL_RESOLUTION_FAILED:
		return "EXTERNAL_RESOLUTION_FAILED";
	case DMUI_RESULT_EXTERNAL_RESOLUTION_UNSUPPORTED:
		return "EXTERNAL_RESOLUTION_UNSUPPORTED";
	case DMUI_RESULT_FILE_NOT_FOUND:
		return "FILE_NOT_FOUND";
	case DMUI_RESULT_ACCESS_DENIED:
		return "ACCESS_DENIED";
	case DMUI_RESULT_IMAGE_TOO_LARGE:
		return "IMAGE_TOO_LARGE";
	case DMUI_RESULT_IMAGE_DECODE_FAILED:
		return "IMAGE_DECODE_FAILED";
	case DMUI_RESULT_IMAGE_DEVICE_FAILED:
		return "IMAGE_DEVICE_FAILED";
	case DMUI_RESULT_TEXT_NOT_FOUND:
		return "TEXT_NOT_FOUND";
	case DMUI_RESULT_FIELD_NOT_FOUND:
		return "FIELD_NOT_FOUND";
	case DMUI_RESULT_DUPLICATE_FIELD:
		return "DUPLICATE_FIELD";
	case DMUI_RESULT_IMGUI_MISMATCH:
		return "IMGUI_MISMATCH";
	default:
		return "UNKNOWN";
	}
}

// A link that did not open drew correctly, so its page keeps working.
static inline int DMUI_IsFailedExternalOpen(DMUI_Result result) DMUI_NOEXCEPT
{
	return result == DMUI_RESULT_EXTERNAL_OPEN_FAILED ||
		result == DMUI_RESULT_EXTERNAL_RESOLUTION_FAILED ||
		result == DMUI_RESULT_EXTERNAL_RESOLUTION_UNSUPPORTED;
}

// ---- Values ----

typedef uint32_t DMUI_HostState;

#define DMUI_HOST_STATE_NOT_INITIALIZED 0u
#define DMUI_HOST_STATE_WAITING_FOR_PRESENT 1u
#define DMUI_HOST_STATE_INITIALIZING 2u
#define DMUI_HOST_STATE_READY 3u
#define DMUI_HOST_STATE_UNAVAILABLE 4u

typedef uint32_t DMUI_UnavailableReason;

#define DMUI_UNAVAILABLE_NONE 0u
#define DMUI_UNAVAILABLE_HOST_DISABLED 1u
#define DMUI_UNAVAILABLE_BACKEND_FAILED 2u

typedef uint32_t DMUI_PageKind;

#define DMUI_PAGE_KIND_SETTINGS 1u
#define DMUI_PAGE_KIND_OVERLAY 2u

// Shared by status, notifications, diagnostics, and field feedback.
typedef uint32_t DMUI_Severity;

#define DMUI_SEVERITY_INFO 0u
#define DMUI_SEVERITY_SUCCESS 1u
#define DMUI_SEVERITY_WARNING 2u
#define DMUI_SEVERITY_ERROR 3u

typedef uint32_t DMUI_FontRole;

#define DMUI_FONT_ROLE_BODY 0u
#define DMUI_FONT_ROLE_TITLE 1u
#define DMUI_FONT_ROLE_HEADING 2u
#define DMUI_FONT_ROLE_SUBHEADING 3u
#define DMUI_FONT_ROLE_SUBTEXT 4u
#define DMUI_FONT_ROLE_MONOSPACE 5u

// A theme color by meaning.
typedef uint32_t DMUI_Tone;

// Keeps the default color.
#define DMUI_TONE_INHERIT 0u
#define DMUI_TONE_MUTED 1u
#define DMUI_TONE_ACCENT 2u
#define DMUI_TONE_ACCENT_MUTED 3u
#define DMUI_TONE_INFO 4u
#define DMUI_TONE_SUCCESS 5u
#define DMUI_TONE_WARNING 6u
#define DMUI_TONE_ERROR 7u
#define DMUI_TONE_DISABLED 8u

typedef uint32_t DMUI_TextSpanFlags;

#define DMUI_TEXT_SPAN_BOLD 0x00000001u
#define DMUI_TEXT_SPAN_ITALIC 0x00000002u
#define DMUI_TEXT_SPAN_UNDERLINE 0x00000004u
#define DMUI_TEXT_SPAN_STRIKETHROUGH 0x00000008u
// A text view reports hover and click on the span.
#define DMUI_TEXT_SPAN_INTERACTIVE 0x00000010u
#define DMUI_TEXT_SPAN_HAS_ROLE 0x00000020u
#define DMUI_TEXT_SPAN_CUSTOM_FOREGROUND 0x00000040u
#define DMUI_TEXT_SPAN_CUSTOM_BACKGROUND 0x00000080u

typedef uint32_t DMUI_TextOptionFlags;

#define DMUI_TEXT_OPTION_WRAP 0x00000001u
#define DMUI_TEXT_OPTION_BULLET 0x00000002u

typedef uint32_t DMUI_TextAlign;

#define DMUI_TEXT_ALIGN_START 0u
#define DMUI_TEXT_ALIGN_CENTER 1u
#define DMUI_TEXT_ALIGN_END 2u

typedef uint32_t DMUI_TextStyle;

#define DMUI_TEXT_STYLE_PLAIN 0u
// A short label on a filled pill.
#define DMUI_TEXT_STYLE_BADGE 1u

typedef uint32_t DMUI_TextViewFlags;

// Stays pinned to the end only while it is scrolled to the end.
#define DMUI_TEXT_VIEW_FOLLOW_TAIL 0x00000001u
// The pointer selects text, and Ctrl+C copies it while the view has focus.
#define DMUI_TEXT_VIEW_SELECTABLE 0x00000002u

typedef uint32_t DMUI_TextViewScrollCommand;

#define DMUI_TEXT_VIEW_SCROLL_NONE 0u
#define DMUI_TEXT_VIEW_SCROLL_PAGE_UP 1u
#define DMUI_TEXT_VIEW_SCROLL_PAGE_DOWN 2u
#define DMUI_TEXT_VIEW_SCROLL_TOP 3u
#define DMUI_TEXT_VIEW_SCROLL_BOTTOM 4u

typedef uint32_t DMUI_TextViewEvents;

#define DMUI_TEXT_VIEW_EVENT_SPAN_HOVERED 0x00000001u
#define DMUI_TEXT_VIEW_EVENT_SPAN_CLICKED 0x00000002u

#define DMUI_TEXT_VIEW_NO_OFFSET SIZE_MAX

typedef uint32_t DMUI_ButtonStyle;

#define DMUI_BUTTON_STYLE_DEFAULT 0u
#define DMUI_BUTTON_STYLE_PRIMARY 1u
#define DMUI_BUTTON_STYLE_SUBTLE 2u

typedef uint32_t DMUI_TextInputStyle;

#define DMUI_TEXT_INPUT_STYLE_PLAIN 0u
// The host's search frame with a magnifier.
#define DMUI_TEXT_INPUT_STYLE_SEARCH 1u

typedef uint32_t DMUI_TextInputFlags;

// Up and Down report HISTORY_PREVIOUS and HISTORY_NEXT instead of navigating.
#define DMUI_TEXT_INPUT_HISTORY_KEYS 0x00000001u
// Tab reports COMPLETION instead of moving focus.
#define DMUI_TEXT_INPUT_COMPLETION_KEY 0x00000002u
// Escape reports CANCELED instead of reverting and leaving the input.
#define DMUI_TEXT_INPUT_CAPTURE_CANCEL 0x00000004u
#define DMUI_TEXT_INPUT_KEEP_FOCUS_ON_SUBMIT 0x00000008u
// Focuses the input if it is inactive.
#define DMUI_TEXT_INPUT_REQUEST_FOCUS 0x00000010u
// The client replaced the buffer's text: show it and place the caret at
// options.cursor.
#define DMUI_TEXT_INPUT_RELOAD 0x00000020u

typedef uint32_t DMUI_TextInputEvents;

#define DMUI_TEXT_INPUT_EVENT_EDITED 0x00000001u
#define DMUI_TEXT_INPUT_EVENT_SUBMITTED 0x00000002u
#define DMUI_TEXT_INPUT_EVENT_HISTORY_PREVIOUS 0x00000004u
#define DMUI_TEXT_INPUT_EVENT_HISTORY_NEXT 0x00000008u
#define DMUI_TEXT_INPUT_EVENT_COMPLETION 0x00000010u
#define DMUI_TEXT_INPUT_EVENT_CANCELED 0x00000020u
#define DMUI_TEXT_INPUT_EVENT_FOCUS_LOST 0x00000040u

typedef uint32_t DMUI_NumericType;

#define DMUI_NUMERIC_TYPE_S8 1u
#define DMUI_NUMERIC_TYPE_U8 2u
#define DMUI_NUMERIC_TYPE_S16 3u
#define DMUI_NUMERIC_TYPE_U16 4u
#define DMUI_NUMERIC_TYPE_S32 5u
#define DMUI_NUMERIC_TYPE_U32 6u
#define DMUI_NUMERIC_TYPE_S64 7u
#define DMUI_NUMERIC_TYPE_U64 8u
#define DMUI_NUMERIC_TYPE_FLOAT 9u
#define DMUI_NUMERIC_TYPE_DOUBLE 10u

typedef uint32_t DMUI_NumericPresentation;

#define DMUI_NUMERIC_PRESENTATION_SLIDER 0u
#define DMUI_NUMERIC_PRESENTATION_DRAG 1u
#define DMUI_NUMERIC_PRESENTATION_INPUT 2u

typedef uint32_t DMUI_NumericFlags;

#define DMUI_NUMERIC_HAS_MINIMUM 0x00000001u
#define DMUI_NUMERIC_HAS_MAXIMUM 0x00000002u
#define DMUI_NUMERIC_HAS_STEP 0x00000004u
#define DMUI_NUMERIC_CLAMP 0x00000008u
// A slider that covers its range by powers, for ranges spanning magnitudes.
#define DMUI_NUMERIC_LOGARITHMIC 0x00000010u

typedef uint32_t DMUI_ChoicePresentation;

#define DMUI_CHOICE_PRESENTATION_DROPDOWN 0u
#define DMUI_CHOICE_PRESENTATION_BUTTONS 1u
#define DMUI_CHOICE_PRESENTATION_LIST 2u

typedef uint32_t DMUI_ColorEditFlags;

#define DMUI_COLOR_EDIT_ALPHA 0x00000001u

#define DMUI_COLOR_EDIT_MAX_PRESETS 64u

typedef uint32_t DMUI_KeyCaptureSlot;

#define DMUI_KEY_CAPTURE_SLOT_KEYBOARD_MOUSE 0u
#define DMUI_KEY_CAPTURE_SLOT_GAMEPAD 1u

typedef uint32_t DMUI_KeyCaptureFlags;

// Adds an unbind button while bound.
#define DMUI_KEY_CAPTURE_ALLOW_CLEAR 0x00000001u
// Shows the binding and captures nothing.
#define DMUI_KEY_CAPTURE_READ_ONLY 0x00000002u

// Room for the longest chord the host accepts, with its terminator.
#define DMUI_KEY_CHORD_CAPACITY 32u

typedef uint32_t DMUI_StringListEvent;

#define DMUI_STRING_LIST_EVENT_NONE 0u
#define DMUI_STRING_LIST_EVENT_ADDED 1u
#define DMUI_STRING_LIST_EVENT_REMOVED 2u

typedef uint32_t DMUI_SectionFlags;

#define DMUI_SECTION_HAS_COUNT 0x00000001u
// The host keeps the open state by section id; COLLAPSED starts it closed.
#define DMUI_SECTION_COLLAPSIBLE 0x00000002u
#define DMUI_SECTION_COLLAPSED 0x00000004u

typedef uint32_t DMUI_FieldLayout;

#define DMUI_FIELD_LAYOUT_LABEL_VALUE 0u
#define DMUI_FIELD_LAYOUT_FULL_SPAN 1u

typedef uint32_t DMUI_FieldFlags;

// The value differs from its default: the row shows Reset and passes the
// changed-only filter.
#define DMUI_FIELD_CHANGED 0x00000001u

typedef uint32_t DMUI_FieldOptionFlags;

// Draws the row inert, with no changed mark and no Reset.
#define DMUI_FIELD_OPTION_VALUE_UNAVAILABLE 0x00000002u
// For a cell whose label is a table header.
#define DMUI_FIELD_OPTION_NO_LABEL 0x00000004u

#define DMUI_FIELD_FEEDBACK_MAX_MESSAGE_BYTES 16384u

// Which control a declared field draws. It fixes the descriptor that declares
// it, where its default comes from, and the value field() reads and writes:
//   TOGGLE       DMUI_ToggleDescriptor      value      uint32_t
//   NUMERIC      DMUI_NumericDescriptor     value      the scalar named by type
//   CHOICE       DMUI_ChoiceDescriptor      selected   int32_t, an option index
//   COLOR        DMUI_ColorEditDescriptor   rgba       uint32_t, 0xRRGGBBAA
//   VECTOR       DMUI_VectorDescriptor      values     componentCount scalars
//   KEY_CAPTURE  DMUI_KeyCaptureDescriptor  binding    a chord buffer
//   TEXT         DMUI_TextInputOptions      (none)     DMUI_TextBuffer
// A chord buffer is char[DMUI_KEY_CHORD_CAPACITY]. TEXT takes its default from
// the declaration's defaultText.
typedef uint32_t DMUI_FieldKind;

#define DMUI_FIELD_KIND_TOGGLE 1u
#define DMUI_FIELD_KIND_NUMERIC 2u
#define DMUI_FIELD_KIND_CHOICE 3u
#define DMUI_FIELD_KIND_COLOR 4u
#define DMUI_FIELD_KIND_VECTOR 5u
#define DMUI_FIELD_KIND_KEY_CAPTURE 6u
#define DMUI_FIELD_KIND_TEXT 7u

typedef uint32_t DMUI_FieldDeclarationFlags;

// The declared default is a placeholder: no changed mark and no Reset.
#define DMUI_FIELD_DECLARATION_NO_DEFAULT 0x00000001u

typedef uint32_t DMUI_LayoutDirection;

#define DMUI_LAYOUT_HORIZONTAL 0u
#define DMUI_LAYOUT_VERTICAL 1u

typedef uint32_t DMUI_LayoutCellKind;

#define DMUI_LAYOUT_CELL_FIT 0u
#define DMUI_LAYOUT_CELL_FILL 1u
#define DMUI_LAYOUT_CELL_UNITS 2u

// The most cells a layout, and columns a table, can declare.
#define DMUI_LAYOUT_MAX_CELLS 8u

typedef uint32_t DMUI_TableColumnFlags;

// The column a sortable table starts sorted by; DESCENDING is its first
// direction.
#define DMUI_TABLE_COLUMN_DEFAULT_SORT 0x00000001u
#define DMUI_TABLE_COLUMN_DESCENDING 0x00000002u

typedef uint32_t DMUI_TableFlags;

#define DMUI_TABLE_SORTABLE 0x00000001u
// A third header click returns the table to unsorted.
#define DMUI_TABLE_SORT_CLEARABLE 0x00000002u
#define DMUI_TABLE_NO_HEADER 0x00000004u

#define DMUI_TABLE_NO_SORT 0xFFFFFFFFu

typedef uint32_t DMUI_PanelFlags;

#define DMUI_PANEL_NO_BACKGROUND 0x00000001u
#define DMUI_PANEL_SCROLLABLE 0x00000002u

typedef uint32_t DMUI_CanvasFlags;

// The canvas takes keyboard and controller focus like a control.
#define DMUI_CANVAS_FOCUSABLE 0x00000001u

typedef uint32_t DMUI_DrawCommandKind;

#define DMUI_DRAW_LINE 1u
#define DMUI_DRAW_RECT 2u
#define DMUI_DRAW_RECT_FILLED 3u
#define DMUI_DRAW_CIRCLE 4u
#define DMUI_DRAW_CIRCLE_FILLED 5u
#define DMUI_DRAW_TRIANGLE 6u
#define DMUI_DRAW_TRIANGLE_FILLED 7u
#define DMUI_DRAW_BEZIER 8u
#define DMUI_DRAW_POLYLINE 9u
#define DMUI_DRAW_POLYGON_FILLED 10u
#define DMUI_DRAW_TEXT 11u
#define DMUI_DRAW_IMAGE 12u
#define DMUI_DRAW_PUSH_CLIP 13u
#define DMUI_DRAW_POP_CLIP 14u

// The most bytes of commands one draw call takes.
#define DMUI_DRAW_MAX_BYTES 1048576u
// The most points one POLYLINE or POLYGON_FILLED takes.
#define DMUI_DRAW_MAX_POINTS 8192u

typedef uint32_t DMUI_ActionFlags;

// A button in the menu's title bar while one of the client's pages is open. One
// per client.
#define DMUI_ACTION_TITLE_BAR 0x00000001u
// Listed in the host's key bindings and fired by its chord.
#define DMUI_ACTION_BINDABLE 0x00000002u

typedef uint32_t DMUI_ActionEventKind;

#define DMUI_ACTION_EVENT_PRESSED 1u
#define DMUI_ACTION_EVENT_RELEASED 2u

typedef uint32_t DMUI_ActionSource;

#define DMUI_ACTION_SOURCE_KEY 1u
#define DMUI_ACTION_SOURCE_BUTTON 2u

typedef uint32_t DMUI_ActionContextPolicy;

#define DMUI_ACTION_CONTEXT_ALWAYS 0u
// Only while the menu is closed, no overlay holds focus, and no host dialog
// shows.
#define DMUI_ACTION_CONTEXT_HOST_INPUT_INACTIVE 1u
// As HOST_INPUT_INACTIVE, and only while the game has no menu of its own open.
#define DMUI_ACTION_CONTEXT_GAMEPLAY_UNOBSTRUCTED 2u

typedef uint32_t DMUI_ActionBindingState;

#define DMUI_ACTION_BINDING_BOUND 0u
#define DMUI_ACTION_BINDING_UNBOUND_USER 1u
#define DMUI_ACTION_BINDING_UNBOUND_DEFAULT_CONFLICT 2u
#define DMUI_ACTION_BINDING_UNBOUND_NEVER_SET 3u
#define DMUI_ACTION_BINDING_UNBOUND_OVERRIDE_CONFLICT 4u
#define DMUI_ACTION_BINDING_UNBOUND_INVALID_OVERRIDE 5u

typedef uint64_t DMUI_ClientHandle;
typedef uint64_t DMUI_PageHandle;
typedef uint64_t DMUI_ActionHandle;
typedef uint64_t DMUI_FrameObserverHandle;
typedef uint64_t DMUI_PageActivityObserverHandle;
typedef uint64_t DMUI_ImageHandle;
typedef uint64_t DMUI_DialogHandle;

#define DMUI_INVALID_CLIENT_HANDLE ((DMUI_ClientHandle)0u)
#define DMUI_INVALID_PAGE_HANDLE ((DMUI_PageHandle)0u)
#define DMUI_INVALID_ACTION_HANDLE ((DMUI_ActionHandle)0u)
#define DMUI_INVALID_FRAME_OBSERVER_HANDLE ((DMUI_FrameObserverHandle)0u)
#define DMUI_INVALID_PAGE_ACTIVITY_OBSERVER_HANDLE ((DMUI_PageActivityObserverHandle)0u)
#define DMUI_INVALID_IMAGE_HANDLE ((DMUI_ImageHandle)0u)
#define DMUI_INVALID_DIALOG_HANDLE ((DMUI_DialogHandle)0u)

typedef uint32_t DMUI_PageActivityKind;

#define DMUI_PAGE_ACTIVITY_ACTIVATED 1u
#define DMUI_PAGE_ACTIVITY_CHANGED 2u
#define DMUI_PAGE_ACTIVITY_DEACTIVATED 3u

// Which descriptor createImage reads, and when the image is usable:
//   PIXELS      DMUI_ImageDescriptor        READY at once
//   FILE        DMUI_FileImageDescriptor    LOADING until decoded
//   D3D11_VIEW  DMUI_D3D11ImageDescriptor   READY at once
typedef uint32_t DMUI_ImageKind;

#define DMUI_IMAGE_KIND_PIXELS 1u
#define DMUI_IMAGE_KIND_FILE 2u
#define DMUI_IMAGE_KIND_D3D11_VIEW 3u

typedef uint32_t DMUI_ImageStatus;

#define DMUI_IMAGE_STATUS_READY 0u
// The render device was replaced. The handle stays owned until released.
#define DMUI_IMAGE_STATUS_INVALIDATED 1u
#define DMUI_IMAGE_STATUS_RELEASED 2u
#define DMUI_IMAGE_STATUS_LOADING 3u
#define DMUI_IMAGE_STATUS_FAILED 4u

typedef uint32_t DMUI_PixelFormat;

// Bytes are ordered R, G, B, A. Alpha is straight, not premultiplied.
#define DMUI_PIXEL_FORMAT_RGBA8_UNORM 1u

typedef uint32_t DMUI_OverlayAnchor;

#define DMUI_OVERLAY_ANCHOR_TOP_LEFT 0u
#define DMUI_OVERLAY_ANCHOR_TOP_RIGHT 1u
#define DMUI_OVERLAY_ANCHOR_BOTTOM_LEFT 2u
#define DMUI_OVERLAY_ANCHOR_BOTTOM_RIGHT 3u
// offset is the window's top-left.
#define DMUI_OVERLAY_ANCHOR_FREE 4u
// offset is the window's top-left; arrangement cannot move it.
#define DMUI_OVERLAY_ANCHOR_SCREEN_POSITION 5u

typedef uint32_t DMUI_OverlayMeasure;

// Sizes grow with the text, so the overlay looks alike at every resolution.
#define DMUI_OVERLAY_MEASURE_UNITS 0u
// Screen pixels, for geometry worked out from the viewport.
#define DMUI_OVERLAY_MEASURE_PIXELS 1u

typedef uint32_t DMUI_OverlayFocusEndReason;

#define DMUI_OVERLAY_FOCUS_END_NONE 0u
#define DMUI_OVERLAY_FOCUS_END_RELEASED 1u
#define DMUI_OVERLAY_FOCUS_END_CANCELED 2u
#define DMUI_OVERLAY_FOCUS_END_SHELL_OPENED 3u
#define DMUI_OVERLAY_FOCUS_END_INTERRUPTED 4u
#define DMUI_OVERLAY_FOCUS_END_HOST_UNAVAILABLE 5u
#define DMUI_OVERLAY_FOCUS_END_CALLBACK_FAILED 6u

typedef uint32_t DMUI_PointerButtons;

#define DMUI_POINTER_BUTTON_LEFT 0x00000001u
#define DMUI_POINTER_BUTTON_RIGHT 0x00000002u
#define DMUI_POINTER_BUTTON_MIDDLE 0x00000004u
#define DMUI_POINTER_BUTTON_X1 0x00000008u
#define DMUI_POINTER_BUTTON_X2 0x00000010u

typedef uint32_t DMUI_DialogKind;

#define DMUI_DIALOG_KIND_CONFIRM 0u
#define DMUI_DIALOG_KIND_TEXT_ENTRY 1u

typedef uint32_t DMUI_DialogEventKind;

#define DMUI_DIALOG_EVENT_PENDING 0u
// Repeats on every poll until resolveDialogSubmission answers it.
#define DMUI_DIALOG_EVENT_SUBMITTED 1u
#define DMUI_DIALOG_EVENT_CANCELED 2u
#define DMUI_DIALOG_EVENT_COMPLETED 3u

typedef uint32_t DMUI_ExternalTargetKind;

#define DMUI_EXTERNAL_TARGET_NONE 0u
#define DMUI_EXTERNAL_TARGET_URI 1u
#define DMUI_EXTERNAL_TARGET_FILE 2u
#define DMUI_EXTERNAL_TARGET_DIRECTORY 3u
// A path inside a mod manager's virtual file system, resolved to its real file.
// It is the absolute path of a file that exists and is not empty.
#define DMUI_EXTERNAL_TARGET_VIRTUAL_FILE 4u
#define DMUI_EXTERNAL_TARGET_VIRTUAL_FILE_PARENT 5u

typedef uint32_t DMUI_LinkAction;

#define DMUI_LINK_ACTION_COPY_TARGET 0u
#define DMUI_LINK_ACTION_OPEN_EXTERNAL 1u

#if defined(_MSC_VER)
#pragma pack(push, 8)
#endif

// ---- By-value types ----

typedef struct DMUI_Vec2
{
	float x;
	float y;
} DMUI_Vec2;

// One cell of a layout or one column of a table. A new cell behavior arrives as
// a new kind, never as a new field.
typedef struct DMUI_LayoutCell
{
	// FIT is as large as its content. Pieces fill a FILL or UNITS cell.
	DMUI_LayoutCellKind kind;
	// FILL: its share of what is left; zero is 1. UNITS: units. FIT: unused.
	float value;
} DMUI_LayoutCell;

// Where a floating window opens, in screen pixels.
typedef struct DMUI_Placement
{
	DMUI_Vec2 position;
	// The point of the window, 0..1 of its size, that sits at position.
	DMUI_Vec2 pivot;
} DMUI_Placement;

// Read the member that matches the DMUI_NumericType beside it: i for signed
// integers, u for unsigned integers, f for FLOAT and DOUBLE.
typedef union DMUI_NumericValue
{
	int64_t i;
	uint64_t u;
	double f;
} DMUI_NumericValue;

// ---- Callbacks ----

// Filled by the host; check structSize before reading a later field.
typedef struct DMUI_HostReadyInfo
{
	uint32_t structSize;
	uint32_t abiMajor;
} DMUI_HostReadyInfo;

// Filled by the host; check structSize before reading a later field.
typedef struct DMUI_PageActivityInfo
{
	uint32_t structSize;
	DMUI_PageActivityKind kind;
	DMUI_PageHandle previousPage;
	DMUI_PageHandle activePage;
} DMUI_PageActivityInfo;

// Filled by the host; check structSize before reading a later field.
typedef struct DMUI_ActionEvent
{
	uint32_t structSize;
	DMUI_ActionEventKind kind;
	DMUI_ActionSource source;
	DMUI_ActionHandle action;
} DMUI_ActionEvent;

// Called once, when the host can draw. It is not a page callback, so the UI
// table is not callable. A fault here disables everything the client
// registered.
typedef void (DMUI_CALL *DMUI_HostReadyCallback)(
	const DMUI_HostReadyInfo* info,
	void* userData);
// Called instead of onHostReady when the host will not draw.
typedef void (DMUI_CALL *DMUI_HostUnavailableCallback)(
	DMUI_UnavailableReason reason,
	void* userData);
// The only place the UI table is callable. Return the first failing result of
// the frame. Any result but OK, or a fault, disables the page for the rest of
// the session.
typedef DMUI_Result (DMUI_CALL *DMUI_PageDrawCallback)(void* userData);
typedef void (DMUI_CALL *DMUI_PageActivityCallback)(
	const DMUI_PageActivityInfo* info,
	void* userData);
// Once per frame, before the host draws, while it is ready. It must not draw.
typedef void (DMUI_CALL *DMUI_FrameCallback)(void* userData);
// Beside frame observers; return promptly, and do not draw. Events arrive in
// order and are never merged: one physical press is one PRESSED and one
// RELEASED, and a button in the menu sends PRESSED only. When 512 events wait, a
// new press is dropped together with its release. Any result but OK quarantines
// the action.
typedef DMUI_Result (DMUI_CALL *DMUI_ActionCallback)(
	const DMUI_ActionEvent* event,
	void* userData);

// Called only during the call the buffer was passed to, and never reentered. It
// must not draw. On success data and capacity describe storage of at least
// minimumCapacity bytes that keeps the earlier bytes. On failure they are left
// as they were.
typedef DMUI_Result (DMUI_CALL *DMUI_ResizeTextBufferFn)(
	void* userData,
	size_t minimumCapacity,
	char** data,
	size_t* capacity) DMUI_NOEXCEPT;

// ---- Registration ----

// Strings are copied.
typedef struct DMUI_ClientDescriptor
{
	uint32_t structSize;
	// DMUI_MAKE_VERSION; shown to the player.
	uint32_t version;
	// Unique across all clients, and the owner name of its translation files.
	const char* id;
	const char* displayName;
	// Both callbacks are required. The host calls exactly one of them, once.
	DMUI_HostReadyCallback onHostReady;
	DMUI_HostUnavailableCallback onHostUnavailable;
	void* userData;
	const char* icon;
} DMUI_ClientDescriptor;

// Strings are copied.
typedef struct DMUI_CategoryDescriptor
{
	uint32_t structSize;
	int32_t sortKey;
	const char* id;
	const char* displayName;
	const char* icon;
} DMUI_CategoryDescriptor;

// Strings are copied.
typedef struct DMUI_PageDescriptor
{
	uint32_t structSize;
	DMUI_PageKind kind;
	int32_t sortKey;
	const char* id;
	const char* displayName;
	// Null or empty for none; otherwise a category this client registered.
	const char* categoryId;
	const char* summary;
	const char* icon;
	DMUI_PageDrawCallback draw;
	void* userData;
} DMUI_PageDescriptor;

// One command a player can trigger from search, a button, or a key. Strings
// are copied.
typedef struct DMUI_ActionDescriptor
{
	uint32_t structSize;
	// Every action is in search; a flag or a page adds more ways to run it.
	DMUI_ActionFlags flags;
	// Unique across all clients, since saved bindings key on it. Dotted
	// ("mymod.toggle"): two or more segments, each a letter followed by
	// letters, digits, '_', or '-'.
	const char* id;
	const char* displayName;
	const char* icon;
	const char* tooltip;
	// BINDABLE only: the default chord, such as "Ctrl+F5": up to three keys
	// after any of Shift, Ctrl, and Alt, in at most 31 bytes. Null or "none"
	// for unbound.
	const char* suggestedChord;
	DMUI_ActionCallback callback;
	void* userData;
	int32_t sortKey;
	// BINDABLE only: when the chord may fire.
	DMUI_ActionContextPolicy contextPolicy;
	// One of this client's SETTINGS pages, for a button beside its title. Zero
	// for none.
	DMUI_PageHandle page;
} DMUI_ActionDescriptor;

typedef struct DMUI_ActionBindingInfo
{
	uint32_t structSize;
	DMUI_ActionBindingState state;
	// Empty unless state is BOUND.
	char chord[DMUI_KEY_CHORD_CAPACITY];
} DMUI_ActionBindingInfo;

typedef struct DMUI_FrameObserverDescriptor
{
	uint32_t structSize;
	DMUI_FrameCallback callback;
	void* userData;
} DMUI_FrameObserverDescriptor;

typedef struct DMUI_PageActivityObserverDescriptor
{
	uint32_t structSize;
	DMUI_PageActivityCallback callback;
	void* userData;
} DMUI_PageActivityObserverDescriptor;

typedef struct DMUI_HostStateInfo
{
	uint32_t structSize;
	DMUI_HostState state;
	DMUI_UnavailableReason unavailableReason;
	uint32_t registrationOpen;
	uint32_t clientCount;
	uint32_t pageCount;
	uint32_t demandedOverlayCount;
	uint32_t menuVisible;
} DMUI_HostStateInfo;

// ---- Text ----

// Text the host edits in place. The host keeps no pointer to it after the call.
typedef struct DMUI_TextBuffer
{
	uint32_t structSize;
	// NUL-terminated within capacity.
	char* data;
	// Bytes, terminator included; 1 to INT_MAX.
	size_t capacity;
	// Null fixes the capacity, which then bounds new input.
	DMUI_ResizeTextBufferFn resize;
	void* userData;
} DMUI_TextBuffer;

// One styled byte range of the text a call carries. Spans are sorted by offset,
// do not overlap, and start and end on UTF-8 boundaries inside the text; text
// outside every span draws with defaults.
typedef struct DMUI_TextSpan
{
	uint32_t structSize;
	// text() rejects INTERACTIVE; a text view rejects HAS_ROLE; a text input
	// both.
	DMUI_TextSpanFlags flags;
	// offset and length are bytes.
	size_t offset;
	size_t length;
	DMUI_Tone foreground;
	// Any tone but INHERIT fills translucently.
	DMUI_Tone background;
	// Used instead of the tones with CUSTOM_FOREGROUND and CUSTOM_BACKGROUND.
	uint32_t foregroundColor;
	uint32_t backgroundColor;
	// Used with HAS_ROLE.
	DMUI_FontRole role;
	// Reported with the events of an INTERACTIVE span.
	uint64_t userId;
} DMUI_TextSpan;

typedef struct DMUI_TextOptions
{
	uint32_t structSize;
	DMUI_TextOptionFlags flags;
	// With WRAP, applies to each line.
	DMUI_TextAlign align;
	DMUI_TextStyle style;
	// Colors text outside every span, and fills a BADGE.
	DMUI_Tone tone;
} DMUI_TextOptions;

// Called inside textInput, after this frame's edits and before the text draws;
// never reentered, and it must not draw. On success spans and count describe
// spans over text that stay valid until textInput returns. Any result but OK,
// or invalid spans, is returned by textInput after it draws the text unstyled.
typedef DMUI_Result (DMUI_CALL *DMUI_TextStyleFn)(
	void* userData,
	const char* text,
	size_t length,
	const DMUI_TextSpan** spans,
	uint32_t* count) DMUI_NOEXCEPT;

typedef struct DMUI_TextInputOptions
{
	uint32_t structSize;
	DMUI_TextInputStyle style;
	const char* hint;
	// With RELOAD: the caret, as a byte offset on a UTF-8 boundary.
	size_t cursor;
	DMUI_TextInputFlags flags;
	// Zero is unlimited.
	uint32_t maxBytes;
	// Zero or one is a single line. More has no hint and no history or
	// completion keys.
	uint32_t lines;
	// Null for plain text. Single line only; draws in the monospace role.
	DMUI_TextStyleFn styleSpans;
	void* styleUserData;
} DMUI_TextInputOptions;

// Rewritten by every textInput call. Everything but events is zero while the
// input is inactive.
typedef struct DMUI_TextInputState
{
	uint32_t structSize;
	DMUI_TextInputEvents events;
	uint32_t active;
	float lineHeight;
	// cursor and the selection are byte offsets; equal when nothing is
	// selected.
	size_t cursor;
	size_t selectionStart;
	size_t selectionEnd;
	// Top-left of the caret's line, in screen pixels.
	DMUI_Vec2 caretPosition;
} DMUI_TextInputState;

// A read-only, scrolling, monospace text block. Every pointer is borrowed for
// the call and text is never modified.
typedef struct DMUI_TextViewDescriptor
{
	uint32_t structSize;
	DMUI_TextViewFlags flags;
	const char* id;
	// textLength bytes with no NUL among them.
	const char* text;
	size_t textLength;
	// Every line start, the first zero. A last offset of textLength is a
	// trailing blank line.
	const size_t* lineOffsets;
	// Sorted; matches may overlap and all are matchByteLength long.
	const size_t* matchByteOffsets;
	size_t matchByteLength;
	// May cross lines.
	const DMUI_TextSpan* spans;
	// Change a revision whenever the content it covers changes.
	uint64_t contentRevision;
	uint64_t matchRevision;
	uint64_t spanRevision;
	// Absolute index of line 0. Raise it by the lines trimmed from the front to
	// keep the reader's place.
	uint64_t firstLineNumber;
	uint32_t lineCount;
	uint32_t matchCount;
	uint32_t spanCount;
	// Zero fills a FILL cell, or shows every line outside one.
	float heightUnits;
} DMUI_TextViewDescriptor;

// Kept by the client between frames for one text view. Zero-initialize it, then
// set activeMatch and revealByteOffset to DMUI_TEXT_VIEW_NO_OFFSET.
typedef struct DMUI_TextViewState
{
	uint32_t structSize;
	// One-shot request; reset by a successful draw.
	DMUI_TextViewScrollCommand scrollCommand;
	// The descriptor's revisions as last drawn; a mismatch clears activeMatch
	// and the reveal.
	uint64_t contentRevision;
	uint64_t matchRevision;
	size_t activeMatch;
	// One-shot request to scroll to a byte; reset by a successful draw.
	size_t revealByteOffset;
	// Output: the span this frame's events name, or DMUI_TEXT_VIEW_NO_OFFSET.
	size_t spanIndex;
	uint64_t userId;
	// Output: the view shows its end.
	uint32_t atBottom;
	DMUI_TextViewEvents events;
} DMUI_TextViewState;

// ---- Rows and sections ----

// A hand-written row: label on the left, the client's controls on the right.
typedef struct DMUI_FieldDescriptor
{
	uint32_t structSize;
	DMUI_FieldLayout layout;
	DMUI_FieldFlags flags;
	const char* id;
	// Required for LABEL_VALUE. FULL_SPAN with none gives the client the whole
	// row.
	const char* label;
	const char* help;
} DMUI_FieldDescriptor;

// A message shown with one field. Copied, and kept until that field ends.
typedef struct DMUI_FieldFeedback
{
	uint32_t structSize;
	DMUI_Severity severity;
	// At most DMUI_FIELD_FEEDBACK_MAX_MESSAGE_BYTES. Null or empty clears the
	// field's feedback.
	const char* message;
} DMUI_FieldFeedback;

// One section a declared field sits under. Strings are copied.
typedef struct DMUI_FieldSection
{
	uint32_t structSize;
	// Shown in search results for a page that has not been drawn yet.
	const char* title;
} DMUI_FieldSection;

// One field, declared once and placed by id with field(). Everything it points
// to is copied, option and preset arrays included.
typedef struct DMUI_FieldDeclaration
{
	uint32_t structSize;
	DMUI_FieldKind kind;
	// Unique within the client.
	const char* id;
	// Required: it titles the row and its search result.
	const char* label;
	const char* help;
	// The id of the page that places it.
	const char* pageId;
	// Outermost first; null with a zero count for none.
	const DMUI_FieldSection* sections;
	// Matched by search and never shown.
	const char* searchWords;
	// The kind's descriptor (see DMUI_FieldKind). Its range is how far the
	// control reaches. A TEXT styler is not kept: pass it with each placement.
	const void* descriptor;
	// TEXT only: the default value.
	const char* defaultText;
	uint32_t sectionCount;
	DMUI_FieldDeclarationFlags flags;
} DMUI_FieldDeclaration;

// Overrides for one placement of a declared field. In a layout or table cell a
// field draws compact: its label with the control, not a full row.
typedef struct DMUI_FieldOptions
{
	uint32_t structSize;
	DMUI_FieldOptionFlags flags;
	// Null keeps the declared label.
	const char* label;
	// Null keeps the declared one. Otherwise a descriptor of the declared kind,
	// for this frame; its value is this frame's default.
	const void* descriptor;
	// Null for none.
	const DMUI_FieldFeedback* feedback;
} DMUI_FieldOptions;

typedef struct DMUI_FieldResult
{
	uint32_t structSize;
	uint32_t changed;
	uint32_t completed;
	// The row's Reset wrote the default into the value; changed and completed
	// are set too.
	uint32_t reset;
} DMUI_FieldResult;

typedef struct DMUI_SectionDescriptor
{
	uint32_t structSize;
	DMUI_SectionFlags flags;
	// With HAS_COUNT: shown after the title.
	uint32_t count;
	const char* id;
	// With no title and no icon the section is a plain rule.
	const char* title;
	const char* icon;
	// Muted text at the right end of the header, such as a date. Null for none.
	const char* detail;
} DMUI_SectionDescriptor;

// ---- Controls ----

// The one control with text of its own; every other gets its label from a
// field.
typedef struct DMUI_ToggleDescriptor
{
	uint32_t structSize;
	uint32_t value;
	const char* id;
	// Optional text beside the box that toggles it too.
	const char* label;
} DMUI_ToggleDescriptor;

typedef struct DMUI_ToggleResult
{
	uint32_t structSize;
	uint32_t value;
	uint32_t changed;
	uint32_t completed;
} DMUI_ToggleResult;

// value, minimum, maximum, step, and stepOrigin must be finite and
// representable in type.
typedef struct DMUI_NumericDescriptor
{
	uint32_t structSize;
	DMUI_NumericType type;
	// SLIDER needs both bounds.
	DMUI_NumericPresentation presentation;
	// CLAMP keeps every result inside the bounds present; without it a typed
	// value may leave them.
	DMUI_NumericFlags flags;
	// DRAG only: change per pixel dragged. Zero is 1 for integers and 0.01 for
	// FLOAT and DOUBLE.
	float dragSpeed;
	const char* id;
	// printf-style with one conversion (f F e E g G, or d i u x X for
	// integers); %% is a percent sign. Null is the type's default. At most 63
	// bytes.
	const char* format;
	// Appended with no space added. At most 31 bytes as passed.
	const char* unit;
	DMUI_NumericValue value;
	// Read with HAS_MINIMUM and HAS_MAXIMUM. A reversed pair is swapped.
	DMUI_NumericValue minimum;
	DMUI_NumericValue maximum;
	// With HAS_STEP: positive; every edit snaps to stepOrigin + n * step.
	DMUI_NumericValue step;
	DMUI_NumericValue stepOrigin;
} DMUI_NumericDescriptor;

typedef struct DMUI_NumericResult
{
	uint32_t structSize;
	uint32_t changed;
	uint32_t completed;
	DMUI_NumericValue value;
} DMUI_NumericResult;

// Several numbers of one type in equal cells. Every field shared with
// DMUI_NumericDescriptor means the same and applies to each component.
typedef struct DMUI_VectorDescriptor
{
	uint32_t structSize;
	DMUI_NumericType type;
	const char* id;
	const char* format;
	const char* unit;
	DMUI_NumericFlags flags;
	// 2 to 4.
	uint32_t componentCount;
	DMUI_NumericValue values[4];
	DMUI_NumericValue minimum;
	DMUI_NumericValue maximum;
	DMUI_NumericValue step;
	DMUI_NumericValue stepOrigin;
} DMUI_VectorDescriptor;

typedef struct DMUI_VectorResult
{
	uint32_t structSize;
	uint32_t changed;
	uint32_t completed;
	DMUI_NumericValue values[4];
} DMUI_VectorResult;

typedef struct DMUI_ChoiceOption
{
	uint32_t structSize;
	// Zero shows the option but it cannot be chosen.
	uint32_t enabled;
	const char* label;
	// Null for none.
	const char* tooltip;
} DMUI_ChoiceOption;

typedef struct DMUI_ChoiceDescriptor
{
	uint32_t structSize;
	// Zero disables the control.
	uint32_t optionCount;
	const char* id;
	const DMUI_ChoiceOption* options;
	// Shown when selected is not an option's index; null for nothing.
	const char* unmatchedLabel;
	// An index into options. Any other value is unmatched and is never written
	// back.
	int32_t selected;
	DMUI_ChoicePresentation presentation;
} DMUI_ChoiceDescriptor;

typedef struct DMUI_ChoiceResult
{
	uint32_t structSize;
	int32_t selected;
	uint32_t changed;
	uint32_t completed;
} DMUI_ChoiceResult;

// One swatch under a color edit.
typedef struct DMUI_ColorPreset
{
	uint32_t structSize;
	uint32_t rgba;
	const char* name;
	// Null for none.
	const char* tooltip;
} DMUI_ColorPreset;

// The RGB(A) inputs with their picker, then the presets as swatches.
typedef struct DMUI_ColorEditDescriptor
{
	uint32_t structSize;
	// At most DMUI_COLOR_EDIT_MAX_PRESETS.
	uint32_t presetCount;
	const char* id;
	const DMUI_ColorPreset* presets;
	// Added to every swatch's tooltip; null for none.
	const char* presetsLabel;
	uint32_t rgba;
	// Without ALPHA the alpha byte passes through unchanged, also when a swatch
	// is chosen.
	DMUI_ColorEditFlags flags;
} DMUI_ColorEditDescriptor;

typedef struct DMUI_ColorEditResult
{
	uint32_t structSize;
	uint32_t rgba;
	uint32_t changed;
	uint32_t completed;
} DMUI_ColorEditResult;

// Shows a key binding and captures a new one. Pressing it takes the next chord
// of the slot; Escape or the controller B button cancels.
typedef struct DMUI_KeyCaptureDescriptor
{
	uint32_t structSize;
	DMUI_KeyCaptureSlot slot;
	DMUI_KeyCaptureFlags flags;
	const char* id;
	// A chord such as "Ctrl+F5". Null, empty, or "none" is unbound; an
	// unrecognized one shows as invalid.
	const char* binding;
	// Not empty: shown instead of the binding, for a client whose bindings are
	// not host chords.
	const char* displayText;
	// Shown before the warning; null for none.
	const char* tooltip;
	// Explains a conflict or an invalid binding and tints the control; null for
	// none.
	const char* warning;
} DMUI_KeyCaptureDescriptor;

// The client stores the chord; binding an action to it is separate.
typedef struct DMUI_KeyCaptureResult
{
	uint32_t structSize;
	uint32_t changed;
	uint32_t completed;
	// The new binding on the frame changed is set, "none" when cleared;
	// otherwise empty.
	char chord[DMUI_KEY_CHORD_CAPACITY];
} DMUI_KeyCaptureResult;

// One row per item with a remove button, then an input that adds one. The
// client owns the list and applies each event to it.
typedef struct DMUI_StringListDescriptor
{
	uint32_t structSize;
	uint32_t itemCount;
	// Limit on a new item; zero is unlimited.
	uint32_t maxBytes;
	const char* id;
	const char* const* items;
	// The empty add input's hint; null for none.
	const char* addHint;
} DMUI_StringListDescriptor;

typedef struct DMUI_StringListResult
{
	uint32_t structSize;
	DMUI_StringListEvent event;
	// REMOVED: the removed item's index.
	uint32_t index;
	// ADDED: the new text, owned by the host until the client's next UI call.
	const char* added;
} DMUI_StringListResult;

// ---- Pieces ----

typedef struct DMUI_ButtonDescriptor
{
	uint32_t structSize;
	// Zero greys the button; set it to draw a working one.
	uint32_t enabled;
	DMUI_ButtonStyle style;
	// Null or empty uses label as the id; one of the two is required.
	const char* id;
	const char* label;
	const char* icon;
	// Also shown while the button is disabled; null for none.
	const char* tooltip;
} DMUI_ButtonDescriptor;

// No options yet; null is the same.
typedef struct DMUI_SelectableOptions
{
	uint32_t structSize;
} DMUI_SelectableOptions;

typedef struct DMUI_ProgressBarOptions
{
	uint32_t structSize;
	DMUI_Tone tone;
	// Drawn over the bar; null for none.
	const char* overlayText;
} DMUI_ProgressBarOptions;

// A busy indicator with no progress value.
typedef struct DMUI_SpinnerDescriptor
{
	uint32_t structSize;
	// Zero is the line height.
	float sizeUnits;
	const char* id;
} DMUI_SpinnerDescriptor;

typedef struct DMUI_ImageDrawOptions
{
	uint32_t structSize;
	// Zero is no tint.
	uint32_t tint;
	DMUI_Vec2 uv0;
	// {0, 0} means {1, 1}, the whole image.
	DMUI_Vec2 uv1;
	// Zero is the image's own height. The image keeps its shape and fits its
	// cell.
	float heightUnits;
} DMUI_ImageDrawOptions;

typedef struct DMUI_PlotReferenceLine
{
	uint32_t structSize;
	float value;
	uint32_t color;
} DMUI_PlotReferenceLine;

// A line plot of float samples.
typedef struct DMUI_PlotDescriptor
{
	uint32_t structSize;
	uint32_t sampleCount;
	// A ring of sampleCount values, read from sampleOffset.
	const float* samples;
	// Drawn over the plot; null for none.
	const char* overlayText;
	const DMUI_PlotReferenceLine* referenceLines;
	uint32_t sampleOffset;
	uint32_t referenceLineCount;
	// The sample values at the bottom and the top of the plot.
	float minimum;
	float maximum;
	// Zero is the host default.
	float heightUnits;
	// The line's color.
	DMUI_Tone tone;
} DMUI_PlotDescriptor;

// Something for the OS or an application to open. No shell interpreter and no
// placeholder expansion run on any string.
typedef struct DMUI_ExternalOpenDescriptor
{
	uint32_t structSize;
	DMUI_ExternalTargetKind targetKind;
	uint32_t argumentCount;
	const char* target;
	// Null: the OS handler for target opens it, and arguments and
	// workingDirectory must be unset. Otherwise an absolute executable path.
	const char* application;
	// argv is application, these, then target unless targetKind is NONE.
	const char* const* arguments;
	const char* workingDirectory;
} DMUI_ExternalOpenDescriptor;

// One button of a link row.
typedef struct DMUI_LinkDescriptor
{
	uint32_t structSize;
	// Zero greys the button.
	uint32_t enabled;
	DMUI_LinkAction action;
	const char* label;
	// Null or empty shows the target.
	const char* tooltip;
	const char* icon;
	// Required. COPY_TARGET copies its target; OPEN_EXTERNAL opens it as
	// openExternal would.
	const DMUI_ExternalOpenDescriptor* external;
} DMUI_LinkDescriptor;

// One collapsible question. The host keeps its open state by id.
typedef struct DMUI_FaqEntry
{
	uint32_t structSize;
	const char* id;
	const char* question;
	const char* answer;
} DMUI_FaqEntry;

// A boxed region as wide as its cell. On a horizontal line, panels stretch to
// the line's height.
typedef struct DMUI_PanelDescriptor
{
	uint32_t structSize;
	DMUI_PanelFlags flags;
	// Zero fits the content, or fills a FILL cell of a vertical layout.
	float heightUnits;
	const char* id;
} DMUI_PanelDescriptor;

// ---- Layout and table ----

// Cells the client fills with nextCell. HORIZONTAL cells sit side by side;
// cells past the last start a new line, and cells that do not fit wrap.
// VERTICAL cells stack, exactly the cells declared, and FILL cells share the
// height left in the page, in a panel with a height, or in an outer FILL cell.
// A vertical layout with a FILL cell takes the rest of the visible page, so
// what belongs under it goes inside it as a FIT cell.
typedef struct DMUI_LayoutDescriptor
{
	uint32_t structSize;
	DMUI_LayoutDirection direction;
	// 1 to DMUI_LAYOUT_MAX_CELLS.
	uint32_t cellCount;
	const char* id;
	const DMUI_LayoutCell* cells;
} DMUI_LayoutDescriptor;

typedef struct DMUI_TableColumn
{
	uint32_t structSize;
	DMUI_TableColumnFlags flags;
	// The header text; required, and may be empty.
	const char* label;
	// The cell every row gets in this column.
	DMUI_LayoutCell cell;
} DMUI_TableColumn;

// A layout whose cells are a table's, under a header row unless NO_HEADER; fill
// it with nextCell, column by column.
typedef struct DMUI_TableDescriptor
{
	uint32_t structSize;
	DMUI_TableFlags flags;
	// 1 to DMUI_LAYOUT_MAX_CELLS.
	uint32_t columnCount;
	// Lets the host report which rows are on screen. Zero: the client draws
	// every row.
	uint32_t rowCount;
	// Scrolls the rows under a frozen header. Zero shows every row, or fills a
	// FILL cell.
	float heightUnits;
	const char* id;
	const DMUI_TableColumn* columns;
} DMUI_TableDescriptor;

// Draw rows firstRow up to, not including, lastRow, every column of each.
typedef struct DMUI_TableResult
{
	uint32_t structSize;
	uint32_t firstRow;
	uint32_t lastRow;
	// DMUI_TABLE_NO_SORT while unsorted.
	uint32_t sortColumn;
	uint32_t sortDescending;
	// Set on the frame the order changes.
	uint32_t sortChanged;
} DMUI_TableResult;

typedef struct DMUI_CellOptions
{
	uint32_t structSize;
	// Fills a table cell. Zero draws none.
	uint32_t background;
} DMUI_CellOptions;

// ---- Tooltip and popup ----

typedef struct DMUI_TooltipOptions
{
	uint32_t structSize;
	// Null opens at the last piece drawn.
	const DMUI_Placement* placement;
} DMUI_TooltipOptions;

typedef struct DMUI_PopupDescriptor
{
	uint32_t structSize;
	const char* id;
	// Null opens under the last piece drawn.
	const DMUI_Placement* placement;
} DMUI_PopupDescriptor;

// No options yet; null is the same.
typedef struct DMUI_HoverOptions
{
	uint32_t structSize;
} DMUI_HoverOptions;

// ---- Questions ----

// Sizes of the current style, in pixels, for drawing.
typedef struct DMUI_StyleMetrics
{
	uint32_t structSize;
	// fontSize and frameHeight are the current font's.
	float fontSize;
	float frameHeight;
	// The body font's height here: one unit.
	float unit;
	float alpha;
	float frameRounding;
} DMUI_StyleMetrics;

// Colors of the active theme, packed 0xRRGGBBAA, for drawing.
typedef struct DMUI_ThemeTokens
{
	uint32_t structSize;
	uint32_t text;
	uint32_t muted;
	uint32_t accent;
	uint32_t accentMuted;
	uint32_t info;
	uint32_t success;
	uint32_t warning;
	uint32_t error;
	uint32_t disabled;
	uint32_t rowAlt;
	uint32_t windowBackground;
	// The accent, or the text color when the player turns icon color off.
	uint32_t icon;
} DMUI_ThemeTokens;

// Pointer input the host did not take. Everything is zero unless the drawing
// page holds overlay focus. Edges are per frame and are not queued.
typedef struct DMUI_PointerState
{
	uint32_t structSize;
	// The drawing page owns the pointer.
	uint32_t active;
	// A host window or popup takes hover and wheel now.
	uint32_t captured;
	// Only presses that landed on no host window, and the release of such a
	// press.
	DMUI_PointerButtons down;
	DMUI_PointerButtons pressed;
	DMUI_PointerButtons released;
	// position and viewport are screen pixels from the top-left.
	DMUI_Vec2 position;
	DMUI_Vec2 viewport;
	// Notches; positive y is away from the user, positive x is right.
	DMUI_Vec2 wheel;
} DMUI_PointerState;

typedef struct DMUI_TimeInfo
{
	uint32_t structSize;
	// Since the previous frame.
	float deltaSeconds;
	// The host's frame clock; for animation, not wall time.
	double seconds;
} DMUI_TimeInfo;

// ---- Drawing ----

// A box as wide as its cell, reserved for the client to draw in with draw().
typedef struct DMUI_CanvasDescriptor
{
	uint32_t structSize;
	DMUI_CanvasFlags flags;
	float heightUnits;
	const char* id;
} DMUI_CanvasDescriptor;

typedef struct DMUI_CanvasResult
{
	uint32_t structSize;
	uint32_t hovered;
	uint32_t pressed;
	uint32_t held;
	uint32_t focused;
	// The reserved rectangle, in screen pixels.
	DMUI_Vec2 min;
	DMUI_Vec2 max;
	// The pointer, in screen pixels, while hovered or held; zero otherwise.
	DMUI_Vec2 pointer;
} DMUI_CanvasResult;

// The header every draw() command starts with. Commands lie end to end in one
// buffer; any points or text follow the command's struct directly. Positions
// are screen pixels.
typedef struct DMUI_DrawCommand
{
	DMUI_DrawCommandKind kind;
	// The whole command in bytes, trailing points or text included; a multiple
	// of 8.
	uint32_t size;
} DMUI_DrawCommand;

typedef struct DMUI_DrawLine
{
	DMUI_DrawCommand command;
	DMUI_Vec2 p1;
	DMUI_Vec2 p2;
	uint32_t color;
	float thickness;
} DMUI_DrawLine;

// RECT and RECT_FILLED.
typedef struct DMUI_DrawRect
{
	DMUI_DrawCommand command;
	DMUI_Vec2 min;
	DMUI_Vec2 max;
	uint32_t color;
	float rounding;
	// RECT only.
	float thickness;
} DMUI_DrawRect;

// CIRCLE and CIRCLE_FILLED.
typedef struct DMUI_DrawCircle
{
	DMUI_DrawCommand command;
	DMUI_Vec2 center;
	float radius;
	uint32_t color;
	// Zero lets the host choose.
	uint32_t segments;
	// CIRCLE only.
	float thickness;
} DMUI_DrawCircle;

// TRIANGLE and TRIANGLE_FILLED.
typedef struct DMUI_DrawTriangle
{
	DMUI_DrawCommand command;
	DMUI_Vec2 p1;
	DMUI_Vec2 p2;
	DMUI_Vec2 p3;
	uint32_t color;
	// TRIANGLE only.
	float thickness;
} DMUI_DrawTriangle;

// A cubic curve from p1 to p4, with p2 and p3 as its control points.
typedef struct DMUI_DrawBezier
{
	DMUI_DrawCommand command;
	DMUI_Vec2 p1;
	DMUI_Vec2 p2;
	DMUI_Vec2 p3;
	DMUI_Vec2 p4;
	uint32_t color;
	float thickness;
	// Zero lets the host choose.
	uint32_t segments;
} DMUI_DrawBezier;

// POLYLINE and POLYGON_FILLED, followed by pointCount DMUI_Vec2 points, at
// most DMUI_DRAW_MAX_POINTS. A filled polygon may be concave.
typedef struct DMUI_DrawPath
{
	DMUI_DrawCommand command;
	uint32_t color;
	// thickness and closed apply to POLYLINE only.
	float thickness;
	uint32_t closed;
	uint32_t pointCount;
} DMUI_DrawPath;

// Followed by textLength bytes of UTF-8, not NUL-terminated.
typedef struct DMUI_DrawText
{
	DMUI_DrawCommand command;
	DMUI_Vec2 position;
	uint32_t color;
	// Pixels. Zero is the current size.
	float fontSize;
	uint32_t textLength;
} DMUI_DrawText;

typedef struct DMUI_DrawImage
{
	DMUI_DrawCommand command;
	DMUI_ImageHandle image;
	DMUI_Vec2 min;
	DMUI_Vec2 max;
	DMUI_Vec2 uv0;
	// {0, 0} means {1, 1}, the whole image.
	DMUI_Vec2 uv1;
	// Zero is no tint.
	uint32_t tint;
} DMUI_DrawImage;

// POP_CLIP is the bare DMUI_DrawCommand header.
typedef struct DMUI_DrawPushClip
{
	DMUI_DrawCommand command;
	DMUI_Vec2 min;
	DMUI_Vec2 max;
	// Zero replaces the current clip instead of narrowing it.
	uint32_t intersectWithCurrent;
} DMUI_DrawPushClip;

// ---- Dear ImGui hatch ----

// The Dear ImGui commit the host is built from, on the docking branch.
#define DMUI_IMGUI_COMMIT "144727fad6ded3055d388dadc4072c9c25ee1891"

typedef void* (DMUI_CALL *DMUI_ImGuiAllocateFn)(size_t size, void* userData);
typedef void (DMUI_CALL *DMUI_ImGuiFreeFn)(void* pointer, void* userData);

// What IMGUI_CHECKVERSION compares, from the client's own build of Dear ImGui.
// The host accepts only its own exact build.
typedef struct DMUI_ImGuiRequest
{
	uint32_t structSize;
	// sizeof ImGuiIO; the rest are sizeof the type each names.
	uint32_t ioSize;
	uint32_t styleSize;
	uint32_t vec2Size;
	uint32_t vec4Size;
	uint32_t drawVertSize;
	uint32_t drawIdxSize;
	// IMGUI_VERSION.
	const char* version;
	// The Dear ImGui commit the client built, as the kit publishes it.
	const char* commit;
} DMUI_ImGuiRequest;

// The host's Dear ImGui context and allocator, valid for the page draw callback
// that asked. The host promises nothing about what is drawn with it. A null
// context means nothing draws here now, as in a closed section: make no call.
typedef struct DMUI_ImGuiAccess
{
	uint32_t structSize;
	void* context;
	DMUI_ImGuiAllocateFn allocate;
	DMUI_ImGuiFreeFn free;
	void* allocatorUserData;
} DMUI_ImGuiAccess;

// ---- Telling the user ----

// Strings are copied. Matching reports are merged into one.
typedef struct DMUI_DiagnosticDescriptor
{
	uint32_t structSize;
	DMUI_Severity severity;
	// scope and detail may be null; summary is required.
	const char* scope;
	const char* summary;
	const char* detail;
} DMUI_DiagnosticDescriptor;

// Strings are copied.
typedef struct DMUI_NotificationDescriptor
{
	uint32_t structSize;
	DMUI_Severity severity;
	// 0.25 to 30, clamped, counted from when it is first shown. Zero is the
	// host default.
	float durationSeconds;
	// Required. At most 1024 bytes.
	const char* message;
	// Null for none. At most 256 bytes.
	const char* title;
} DMUI_NotificationDescriptor;

// Strings are copied.
typedef struct DMUI_DialogDescriptor
{
	uint32_t structSize;
	DMUI_DialogKind kind;
	// TEXT_ENTRY: 1 to 4096. CONFIRM ignores it.
	uint32_t maxBytes;
	// Required, at most 1024 bytes, as are the optional body and hint.
	const char* title;
	const char* body;
	// Both labels are required, at most 64 bytes each.
	const char* acceptLabel;
	const char* cancelLabel;
	const char* hint;
	// TEXT_ENTRY only; null for none.
	const char* initialText;
} DMUI_DialogDescriptor;

typedef struct DMUI_DialogEvent
{
	uint32_t structSize;
	DMUI_DialogEventKind kind;
	// Bytes the submitted text needs, terminator included.
	uint32_t requiredTextCapacity;
	// SUBMITTED: pass it to resolveDialogSubmission.
	uint64_t submissionId;
} DMUI_DialogEvent;

// ---- Images ----

// Pixels the host copies before returning, with no premultiplication and no
// color conversion.
typedef struct DMUI_ImageDescriptor
{
	uint32_t structSize;
	uint32_t width;
	uint32_t height;
	DMUI_PixelFormat pixelFormat;
	// Bytes per row; at least width * 4.
	size_t rowPitch;
	// At least (height - 1) * rowPitch + width * 4; the last row's padding need
	// not be readable.
	size_t accessibleByteCount;
	const void* pixels;
} DMUI_ImageDescriptor;

typedef struct DMUI_FileImageDescriptor
{
	uint32_t structSize;
	// Copied. A relative path is under the game's Data folder and may not leave
	// it. DDS, PNG, JPEG, BMP, GIF, or TIFF, up to 64 MiB and 8192 pixels a
	// side.
	const char* utf8Path;
} DMUI_FileImageDescriptor;

typedef struct DMUI_D3D11ImageDescriptor
{
	uint32_t structSize;
	// The part of the view that holds the image. Zero is the view's own width
	// or height.
	uint32_t contentWidth;
	uint32_t contentHeight;
	// A live ID3D11ShaderResourceView of a single-sample 2D texture on the
	// game's device. The host takes its own reference.
	void* shaderResourceView;
} DMUI_D3D11ImageDescriptor;

typedef struct DMUI_ImageInfo
{
	uint32_t structSize;
	DMUI_ImageStatus status;
	// Why, when status is FAILED.
	DMUI_Result failure;
	uint32_t contentWidth;
	uint32_t contentHeight;
} DMUI_ImageInfo;

// ---- Overlays ----

// An overlay page's default placement. A placement the player arranged and saved
// wins over these until resetOverlay.
typedef struct DMUI_ManagedOverlayOptions
{
	uint32_t structSize;
	DMUI_OverlayAnchor anchor;
	// What offset and the three sizes are in.
	DMUI_OverlayMeasure measure;
	// Inset from the anchored corner.
	DMUI_Vec2 offset;
	// Applied once whenever it changes. Zero uses minimumSize, or fits the
	// content.
	DMUI_Vec2 size;
	DMUI_Vec2 minimumSize;
	// Zero on an axis is no maximum.
	DMUI_Vec2 maximumSize;
	// 0 to 1.
	float opacity;
	// 0.5 to 3. Multiplies the text and every unit inside the overlay, and with
	// it sizes in UNITS.
	float contentScale;
	uint32_t backgroundVisible;
	uint32_t borderVisible;
	// The player may move and resize it while it holds focus or the shell is
	// open. SCREEN_POSITION cannot move, and no border means no resizing.
	uint32_t allowArrangement;
	// Since minor 1. The game does not pause while the overlay holds focus.
	uint32_t keepGameRunning;
} DMUI_ManagedOverlayOptions;

// position and size are screen pixels.
typedef struct DMUI_OverlayInfo
{
	uint32_t structSize;
	DMUI_OverlayAnchor anchor;
	// In the measure the overlay was configured with.
	DMUI_Vec2 offset;
	DMUI_Vec2 position;
	DMUI_Vec2 size;
	uint64_t changeGeneration;
	uint32_t arrangementCompleted;
	uint32_t visible;
	uint32_t focused;
	// NONE while focused or before the first grant.
	DMUI_OverlayFocusEndReason focusEndReason;
	// Rises with each focus grant.
	uint64_t focusGeneration;
} DMUI_OverlayInfo;

// ---- Services ----

// Strings hold no control character but tab.
typedef struct DMUI_IconResolutionRequest
{
	uint32_t structSize;
	// An icon name to try first; at most 128 bytes.
	const char* explicitName;
	// Text to pick an icon from, such as a title; each at most 256 bytes.
	const char* primaryMetadata;
	const char* secondaryMetadata;
} DMUI_IconResolutionRequest;

// ---- Host table ----

typedef struct DMUI_UIAPI DMUI_UIAPI;

// Any thread; registration only. DUPLICATE_CLIENT_ID.
typedef DMUI_Result (DMUI_CALL *DMUI_RegisterClientFn)(
	const DMUI_ClientDescriptor* descriptor,
	DMUI_ClientHandle* client) DMUI_NOEXCEPT;
// Any thread; registration only. DUPLICATE_CATEGORY_ID for an id the client
// already used.
typedef DMUI_Result (DMUI_CALL *DMUI_RegisterCategoryFn)(
	DMUI_ClientHandle client,
	const DMUI_CategoryDescriptor* descriptor) DMUI_NOEXCEPT;
// Any thread; registration only. DUPLICATE_PAGE_ID for an id the client already
// used; CATEGORY_NOT_FOUND; INVALID_PAGE_KIND.
typedef DMUI_Result (DMUI_CALL *DMUI_RegisterPageFn)(
	DMUI_ClientHandle client,
	const DMUI_PageDescriptor* descriptor,
	DMUI_PageHandle* page) DMUI_NOEXCEPT;
// Any thread, any time. Always fills state, and returns the result that state
// maps to: OK only when the host is READY.
typedef DMUI_Result (DMUI_CALL *DMUI_GetStateFn)(
	DMUI_HostStateInfo* state) DMUI_NOEXCEPT;
// Any thread; it takes effect on the next frame. Opens the menu on one of the
// client's SETTINGS pages and ends any overlay focus. PAGE_NOT_FOUND;
// INVALID_PAGE_KIND for an overlay page.
typedef DMUI_Result (DMUI_CALL *DMUI_SelectPageFn)(
	DMUI_ClientHandle client,
	DMUI_PageHandle page) DMUI_NOEXCEPT;
// Any thread. OVERLAY pages only (INVALID_PAGE_KIND). A demanded page draws
// every frame, with the menu open or closed. It is a switch, not a count, and
// turning it off ends the page's overlay focus.
typedef DMUI_Result (DMUI_CALL *DMUI_SetFrameDemandFn)(
	DMUI_ClientHandle client,
	DMUI_PageHandle page,
	uint32_t demanded) DMUI_NOEXCEPT;
// Any thread; registration only. It cannot be unregistered. A callback that
// faults is dropped.
typedef DMUI_Result (DMUI_CALL *DMUI_RegisterFrameObserverFn)(
	DMUI_ClientHandle client,
	const DMUI_FrameObserverDescriptor* descriptor,
	DMUI_FrameObserverHandle* observer) DMUI_NOEXCEPT;
// Any thread; registration only. It cannot be unregistered. It hears only of
// changes into, out of, or between this client's own pages.
typedef DMUI_Result (DMUI_CALL *DMUI_RegisterPageActivityObserverFn)(
	DMUI_ClientHandle client,
	const DMUI_PageActivityObserverDescriptor* descriptor,
	DMUI_PageActivityObserverHandle* observer) DMUI_NOEXCEPT;
// Any thread, any time. Replaces the client's whole list. The list feeds search
// across pages, so a field is found before its page was ever drawn. A field the
// host refuses is left out and the rest are kept; the result is that of the
// first one refused, DUPLICATE_FIELD for a repeated id.
typedef DMUI_Result (DMUI_CALL *DMUI_DeclareFieldsFn)(
	DMUI_ClientHandle client,
	const DMUI_FieldDeclaration* fields,
	uint32_t count) DMUI_NOEXCEPT;
// Any thread. Opens the menu on the page, opens the sections around the row,
// scrolls to it, and highlights it. fieldId is a declared field's id or a
// hand-written row's. The request waits for the page to draw, and is dropped
// when the player changes page first.
typedef DMUI_Result (DMUI_CALL *DMUI_RevealFieldFn)(
	DMUI_ClientHandle client,
	DMUI_PageHandle page,
	const char* fieldId) DMUI_NOEXCEPT;
// Any thread, any time. DUPLICATE_ACTION_ID for an id any client holds;
// MALFORMED_ACTION_ID; UNKNOWN_CHORD; PAGE_NOT_FOUND; INVALID_PAGE_KIND;
// INVALID_DESCRIPTOR for a second TITLE_BAR action.
typedef DMUI_Result (DMUI_CALL *DMUI_RegisterActionFn)(
	DMUI_ClientHandle client,
	const DMUI_ActionDescriptor* descriptor,
	DMUI_ActionHandle* action) DMUI_NOEXCEPT;
// Any thread, the action's own callback included. No callback for the action
// starts after it returns. From another thread it waits for one that is
// running, so do not hold a lock the callback takes; from the callback itself
// it returns at once. A saved binding is kept and applies again when the id is
// registered again. ACTION_NOT_FOUND.
typedef DMUI_Result (DMUI_CALL *DMUI_UnregisterActionFn)(
	DMUI_ClientHandle client,
	DMUI_ActionHandle action) DMUI_NOEXCEPT;
// Any thread. Actions start enabled. Disabling stops new presses only: a key
// already held still gets its release, and a button stays, greyed.
// ACTION_NOT_FOUND.
typedef DMUI_Result (DMUI_CALL *DMUI_SetActionEnabledFn)(
	DMUI_ClientHandle client,
	DMUI_ActionHandle action,
	uint32_t enabled) DMUI_NOEXCEPT;
// Any thread. Reports the keyboard and mouse binding. ACTION_NOT_FOUND.
typedef DMUI_Result (DMUI_CALL *DMUI_GetActionBindingFn)(
	DMUI_ClientHandle client,
	DMUI_ActionHandle action,
	DMUI_ActionBindingInfo* binding) DMUI_NOEXCEPT;
// Any thread. Replaces the status line all clients share; message is copied
// and required. WARNING and ERROR stay until dismissed; INFO and SUCCESS clear
// after a few seconds.
typedef DMUI_Result (DMUI_CALL *DMUI_SetStatusFn)(
	DMUI_ClientHandle client,
	DMUI_Severity severity,
	const char* message) DMUI_NOEXCEPT;
// Any thread. A repeat of the newest toast is counted on it and not shown
// again. When too many wait, the oldest is dropped without an error.
typedef DMUI_Result (DMUI_CALL *DMUI_PostNotificationFn)(
	DMUI_ClientHandle client,
	const DMUI_NotificationDescriptor* descriptor) DMUI_NOEXCEPT;
// Any thread, including during plugin load. A report with the severity, scope,
// and summary of an earlier one is counted on it. Past 16 distinct reports per
// client, new ones are dropped without an error.
typedef DMUI_Result (DMUI_CALL *DMUI_ReportDiagnosticFn)(
	DMUI_ClientHandle client,
	const DMUI_DiagnosticDescriptor* diagnostic) DMUI_NOEXCEPT;
// Inside one of the client's own page or frame callbacks, while the menu is
// open (NOT_VISIBLE otherwise). The host shows one dialog at a time: BUSY while
// any is open. The dialog is canceled when the menu closes.
typedef DMUI_Result (DMUI_CALL *DMUI_RequestDialogFn)(
	DMUI_ClientHandle client,
	const DMUI_DialogDescriptor* descriptor,
	DMUI_DialogHandle* dialog) DMUI_NOEXCEPT;
// Same place as requestDialog. textBuffer may be null, with a zero capacity,
// unless text is expected; BUFFER_TOO_SMALL then leaves the event pending and
// fills requiredTextCapacity. Once it has reported CANCELED or COMPLETED the
// handle is stale (STALE_HANDLE).
typedef DMUI_Result (DMUI_CALL *DMUI_PollDialogEventFn)(
	DMUI_ClientHandle client,
	DMUI_DialogHandle dialog,
	DMUI_DialogEvent* event,
	char* textBuffer,
	uint32_t textCapacity) DMUI_NOEXCEPT;
// Any thread. A nonzero accepted closes the dialog. Zero reopens the text and
// shows error, which may be null and is at most 1024 bytes. STALE_HANDLE;
// STALE_SUBMISSION when submissionId is not the one pending.
typedef DMUI_Result (DMUI_CALL *DMUI_ResolveDialogSubmissionFn)(
	DMUI_ClientHandle client,
	DMUI_DialogHandle dialog,
	uint64_t submissionId,
	uint32_t accepted,
	const char* error) DMUI_NOEXCEPT;
// Any thread. Closes the dialog and frees its handle before returning; a
// submission still waiting for an answer is dropped. STALE_HANDLE.
typedef DMUI_Result (DMUI_CALL *DMUI_CancelDialogFn)(
	DMUI_ClientHandle client,
	DMUI_DialogHandle dialog) DMUI_NOEXCEPT;
// descriptor is the struct DMUI_ImageKind names. PIXELS and D3D11_VIEW: host
// callback, with the host READY. FILE: any thread, any time; a
// decode failure shows later in getImageInfo. BUSY when the client has too many
// loads queued. UNSUPPORTED_RESOURCE for a format the host cannot use.
typedef DMUI_Result (DMUI_CALL *DMUI_CreateImageFn)(
	DMUI_ClientHandle client,
	DMUI_ImageKind kind,
	const void* descriptor,
	DMUI_ImageHandle* image) DMUI_NOEXCEPT;
// Host callback. PIXELS images only (UNSUPPORTED_RESOURCE). Replaces the whole
// image, and its size may change. STALE_HANDLE for an image that is not READY.
typedef DMUI_Result (DMUI_CALL *DMUI_UpdateImageFn)(
	DMUI_ClientHandle client,
	DMUI_ImageHandle image,
	const DMUI_ImageDescriptor* descriptor) DMUI_NOEXCEPT;
// Any thread. Cancels a load still in progress. STALE_HANDLE.
typedef DMUI_Result (DMUI_CALL *DMUI_ReleaseImageFn)(
	DMUI_ClientHandle client,
	DMUI_ImageHandle image) DMUI_NOEXCEPT;
// Any thread. A released image reports RELEASED until its slot is reused, and
// STALE_HANDLE after.
typedef DMUI_Result (DMUI_CALL *DMUI_GetImageInfoFn)(
	DMUI_ClientHandle client,
	DMUI_ImageHandle image,
	DMUI_ImageInfo* info) DMUI_NOEXCEPT;
// Any thread. OVERLAY pages only (INVALID_PAGE_KIND). PAGE_NOT_FOUND.
typedef DMUI_Result (DMUI_CALL *DMUI_ConfigureOverlayFn)(
	DMUI_ClientHandle client,
	DMUI_PageHandle page,
	const DMUI_ManagedOverlayOptions* options) DMUI_NOEXCEPT;
// Any thread. Forgets the placement the player saved and applies the configured
// one again.
typedef DMUI_Result (DMUI_CALL *DMUI_ResetOverlayFn)(
	DMUI_ClientHandle client,
	DMUI_PageHandle page) DMUI_NOEXCEPT;
// Any thread; it takes effect on the next frame. Focus lets a configured
// overlay with frame demand take the keyboard and mouse while the menu is
// closed. One page holds it: BUSY while the menu is open, which closeMenu ends,
// or another page has it. NO_FRAME_DEMAND; PAGE_NOT_FOUND for an overlay never
// configured; CALLBACK_FAILED for a disabled page. Turning it off always
// succeeds.
typedef DMUI_Result (DMUI_CALL *DMUI_SetOverlayFocusFn)(
	DMUI_ClientHandle client,
	DMUI_PageHandle page,
	uint32_t focused) DMUI_NOEXCEPT;
// Any thread. PAGE_NOT_FOUND for an overlay never configured.
typedef DMUI_Result (DMUI_CALL *DMUI_GetOverlayInfoFn)(
	DMUI_ClientHandle client,
	DMUI_PageHandle page,
	DMUI_OverlayInfo* info) DMUI_NOEXCEPT;
// Any thread; it may read translation files. Needs no client. Looks in
// Interface\Translations\<owner>_<language>.txt, then <owner>_en.txt, then the
// host's own files.
// requiredCapacity counts the terminator and is set whenever the key is found;
// a null buffer with a zero capacity asks for it and returns BUFFER_TOO_SMALL.
// HOST_NOT_READY until the game language is known. TEXT_NOT_FOUND.
typedef DMUI_Result (DMUI_CALL *DMUI_ResolveTextFn)(
	const char* owner,
	const char* key,
	char* buffer,
	uint32_t capacity,
	uint32_t* requiredCapacity) DMUI_NOEXCEPT;
// Any thread, any time; needs no client. The one way to get an icon's code
// point, for a client that puts an icon in its own text or drawing. A
// successful zero glyph means no match.
typedef DMUI_Result (DMUI_CALL *DMUI_ResolveIconGlyphFn)(
	const DMUI_IconResolutionRequest* request,
	uint32_t* glyph) DMUI_NOEXCEPT;
// Any thread; it runs on the caller's thread and may touch the disk. Needs the
// host READY. nativeError may be null; on EXTERNAL_OPEN_FAILED it holds the
// Win32 error. OK means the open was started, not that it finished.
// EXTERNAL_RESOLUTION_FAILED and EXTERNAL_RESOLUTION_UNSUPPORTED for a virtual
// file that cannot be resolved.
typedef DMUI_Result (DMUI_CALL *DMUI_OpenExternalFn)(
	DMUI_ClientHandle client,
	const DMUI_ExternalOpenDescriptor* descriptor,
	uint32_t* nativeError) DMUI_NOEXCEPT;
// Since minor 1. Any thread. Closes the menu while it shows one of the client's
// pages, as when the player closes it; BUSY on any other page. setOverlayFocus
// can follow in the same callback, and selectPage opens the menu again. OK when
// the menu is already closed.
typedef DMUI_Result (DMUI_CALL *DMUI_CloseMenuFn)(
	DMUI_ClientHandle client) DMUI_NOEXCEPT;

// Slots are appended in minor versions; the table never shrinks within a major.
typedef struct DMUI_HostAPI
{
	uint32_t abiMajor;
	const DMUI_UIAPI* ui;
	DMUI_RegisterClientFn registerClient;
	DMUI_RegisterCategoryFn registerCategory;
	DMUI_RegisterPageFn registerPage;
	DMUI_GetStateFn getState;
	DMUI_SelectPageFn selectPage;
	DMUI_SetFrameDemandFn setFrameDemand;
	DMUI_RegisterFrameObserverFn registerFrameObserver;
	DMUI_RegisterPageActivityObserverFn registerPageActivityObserver;
	DMUI_DeclareFieldsFn declareFields;
	DMUI_RevealFieldFn revealField;
	DMUI_RegisterActionFn registerAction;
	DMUI_UnregisterActionFn unregisterAction;
	DMUI_SetActionEnabledFn setActionEnabled;
	DMUI_GetActionBindingFn getActionBinding;
	DMUI_SetStatusFn setStatus;
	DMUI_PostNotificationFn postNotification;
	DMUI_ReportDiagnosticFn reportDiagnostic;
	DMUI_RequestDialogFn requestDialog;
	DMUI_PollDialogEventFn pollDialogEvent;
	DMUI_ResolveDialogSubmissionFn resolveDialogSubmission;
	DMUI_CancelDialogFn cancelDialog;
	DMUI_CreateImageFn createImage;
	DMUI_UpdateImageFn updateImage;
	DMUI_ReleaseImageFn releaseImage;
	DMUI_GetImageInfoFn getImageInfo;
	DMUI_ConfigureOverlayFn configureOverlay;
	DMUI_ResetOverlayFn resetOverlay;
	DMUI_SetOverlayFocusFn setOverlayFocus;
	DMUI_GetOverlayInfoFn getOverlayInfo;
	DMUI_ResolveTextFn resolveText;
	DMUI_ResolveIconGlyphFn resolveIconGlyph;
	DMUI_OpenExternalFn openExternal;
	DMUI_CloseMenuFn closeMenu;
} DMUI_HostAPI;

#if defined(_MSC_VER)
#pragma pack(pop)
#endif

// The one export. Ask for the header's minor, then lower minors of the same
// major, until a table is returned; call only slots introduced at or before
// that minor. A client that needs a newer minor than the host has gets null,
// and the host tells the player which plugin asked.
DMUI_EXPORT const DMUI_HostAPI* DMUI_CALL DMUI_GetAPI(
	uint32_t requestedAbiVersion) DMUI_NOEXCEPT;
