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
#define DMUI_ABI_MINOR 0u
// Major in the low half, as every earlier major asked, so any client can be answered.
#define DMUI_MAKE_ABI_VERSION(major, minor) ((((uint32_t)(major)) & 0xFFFFu) | (((uint32_t)(minor)) << 16u))
#define DMUI_ABI_VERSION_MAJOR(version) ((uint32_t)(version) & 0xFFFFu)
#define DMUI_ABI_VERSION_MINOR(version) ((uint32_t)(version) >> 16u)
#define DMUI_ABI_VERSION DMUI_MAKE_ABI_VERSION(DMUI_ABI_MAJOR, DMUI_ABI_MINOR)

// Rules for every call and struct:
// - Every call returns DMUI_Result. Strings are UTF-8 and borrowed for the call
//   unless marked copied. Colors are packed 0xRRGGBBAA.
// - A struct passed by pointer, in either direction, starts with structSize,
//   set by whoever fills it to its sizeof. The reader touches only the bytes
//   inside it, so a minor may append fields. An array of such structs is walked
//   by its first element's structSize. A host zeroes result bytes it does not
//   know. DMUI_Vec2, DMUI_LayoutCell, DMUI_Placement, and DMUI_NumericValue are
//   passed by value and never change.
// - A size the client gives is in units. One unit is the body font's height at
//   the current scale, whatever font is pushed. Pixels appear only in drawing,
//   in rectangles the host reports, and in overlay options.
// - An unknown value of a look option (presentation, align, tone, style) draws
//   as the default. An unknown kind or flag bit is DMUI_RESULT_INVALID_ARGUMENT.
// - The host translates a whole-string "$key" in any text it draws, from the
//   calling client's translation files and then its own, and draws the text as
//   passed when neither has it.
// - An icon is a name ("gear"). Null or empty lets the host pick one from the
//   title, "none" draws no icon, and an unknown name falls back to the pick.

typedef uint32_t DMUI_Result;

#define DMUI_RESULT_OK 0u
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
#define DMUI_RESULT_CLIENT_CAPABILITY_REQUIRED 19u
#define DMUI_RESULT_SWAPCHAIN_REJECTED 20u
#define DMUI_RESULT_RENDERER_BUSY 21u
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
// field or revealField named an id the client never declared or drew.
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
	case DMUI_RESULT_CLIENT_CAPABILITY_REQUIRED:
		return "CLIENT_CAPABILITY_REQUIRED";
	case DMUI_RESULT_SWAPCHAIN_REJECTED:
		return "SWAPCHAIN_REJECTED";
	case DMUI_RESULT_RENDERER_BUSY:
		return "RENDERER_BUSY";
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
#define DMUI_FONT_ROLE_COUNT 6u

// A theme color by meaning. INHERIT keeps the default.
typedef uint32_t DMUI_Tone;

#define DMUI_TONE_INHERIT 0u
#define DMUI_TONE_MUTED 1u
#define DMUI_TONE_ACCENT 2u
#define DMUI_TONE_ACCENT_MUTED 3u
#define DMUI_TONE_INFO 4u
#define DMUI_TONE_SUCCESS 5u
#define DMUI_TONE_WARNING 6u
#define DMUI_TONE_ERROR 7u
#define DMUI_TONE_DISABLED 8u
#define DMUI_TONE_COUNT 9u

typedef uint32_t DMUI_TextSpanFlags;

#define DMUI_TEXT_SPAN_BOLD 0x00000001u
#define DMUI_TEXT_SPAN_ITALIC 0x00000002u
#define DMUI_TEXT_SPAN_UNDERLINE 0x00000004u
#define DMUI_TEXT_SPAN_STRIKETHROUGH 0x00000008u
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
// A short label on a filled pill, colored by the options' tone.
#define DMUI_TEXT_STYLE_BADGE 1u

typedef uint32_t DMUI_TextViewFlags;

#define DMUI_TEXT_VIEW_FOLLOW_TAIL 0x00000001u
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
#define DMUI_TEXT_INPUT_STYLE_SEARCH 1u

typedef uint32_t DMUI_TextInputFlags;

#define DMUI_TEXT_INPUT_HISTORY_KEYS 0x00000001u
#define DMUI_TEXT_INPUT_COMPLETION_KEY 0x00000002u
#define DMUI_TEXT_INPUT_CAPTURE_CANCEL 0x00000004u
#define DMUI_TEXT_INPUT_KEEP_FOCUS_ON_SUBMIT 0x00000008u
#define DMUI_TEXT_INPUT_REQUEST_FOCUS 0x00000010u
// Take the buffer's text and options.cursor as the new content this frame.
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

#define DMUI_KEY_CAPTURE_ALLOW_CLEAR 0x00000001u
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
#define DMUI_FIELD_RESTART_REQUIRED 0x00000002u

typedef uint32_t DMUI_FieldOptionFlags;

#define DMUI_FIELD_OPTION_RESTART_REQUIRED 0x00000001u
// Draws the row inert, with no changed mark and no Reset.
#define DMUI_FIELD_OPTION_VALUE_UNAVAILABLE 0x00000002u
// For a cell whose label is a table header.
#define DMUI_FIELD_OPTION_NO_LABEL 0x00000004u

#define DMUI_FIELD_FEEDBACK_MAX_MESSAGE_BYTES 16384u

// Which control a declared field draws, and so which descriptor declares it
// and which value field() reads and writes:
//   TOGGLE       DMUI_ToggleDescriptor       uint32_t
//   NUMERIC      DMUI_NumericDescriptor      the scalar named by its type
//   CHOICE       DMUI_ChoiceDescriptor       int32_t, the selected index
//   COLOR        DMUI_ColorEditDescriptor    uint32_t, packed 0xRRGGBBAA
//   VECTOR       DMUI_VectorDescriptor       componentCount scalars of its type
//   KEY_CAPTURE  DMUI_KeyCaptureDescriptor   char[DMUI_KEY_CHORD_CAPACITY]
//   TEXT         DMUI_TextInputOptions       DMUI_TextBuffer
// The default is the descriptor's own value; TEXT takes it from defaultText.
typedef uint32_t DMUI_FieldKind;

#define DMUI_FIELD_KIND_TOGGLE 1u
#define DMUI_FIELD_KIND_NUMERIC 2u
#define DMUI_FIELD_KIND_CHOICE 3u
#define DMUI_FIELD_KIND_COLOR 4u
#define DMUI_FIELD_KIND_VECTOR 5u
#define DMUI_FIELD_KIND_KEY_CAPTURE 6u
#define DMUI_FIELD_KIND_TEXT 7u

typedef uint32_t DMUI_FieldDeclarationFlags;

#define DMUI_FIELD_DECLARATION_RESTART_REQUIRED 0x00000001u
#define DMUI_FIELD_DECLARATION_HAS_ACCEPTED_MINIMUM 0x00000002u
#define DMUI_FIELD_DECLARATION_HAS_ACCEPTED_MAXIMUM 0x00000004u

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

typedef uint32_t DMUI_ActionFlags;

// Shown as a button on the client's toolbar.
#define DMUI_ACTION_TOOLBAR 0x00000001u
// Listed in the host's key bindings and triggered by its chord.
#define DMUI_ACTION_BINDABLE 0x00000002u

typedef uint32_t DMUI_ActionEventKind;

#define DMUI_ACTION_EVENT_PRESSED 1u
#define DMUI_ACTION_EVENT_RELEASED 2u

typedef uint32_t DMUI_ActionSource;

#define DMUI_ACTION_SOURCE_KEY 1u
#define DMUI_ACTION_SOURCE_BUTTON 2u

typedef uint32_t DMUI_ActionContextPolicy;

#define DMUI_ACTION_CONTEXT_ALWAYS 0u
#define DMUI_ACTION_CONTEXT_HOST_INPUT_INACTIVE 1u
#define DMUI_ACTION_CONTEXT_GAMEPLAY_UNOBSTRUCTED 2u

typedef uint32_t DMUI_ActionBindingState;

#define DMUI_ACTION_BINDING_BOUND 0u
#define DMUI_ACTION_BINDING_UNBOUND_USER 1u
#define DMUI_ACTION_BINDING_UNBOUND_DEFAULT_CONFLICT 2u
#define DMUI_ACTION_BINDING_UNBOUND_NEVER_SET 3u
#define DMUI_ACTION_BINDING_UNBOUND_OVERRIDE_CONFLICT 4u
#define DMUI_ACTION_BINDING_UNBOUND_INVALID_OVERRIDE 5u

typedef uint32_t DMUI_ClientCapabilities;

#define DMUI_CLIENT_CAPABILITY_NONE 0u
#define DMUI_CLIENT_CAPABILITY_RENDERER_REPLACEMENT 0x00000001u

typedef uint32_t DMUI_ClientOrigin;

#define DMUI_CLIENT_ORIGIN_NATIVE 0u
#define DMUI_CLIENT_ORIGIN_BRIDGED 1u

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

// Which descriptor createImage reads:
//   PIXELS      DMUI_ImageDescriptor        ready at once; the only kind updateImage takes
//   FILE        DMUI_FileImageDescriptor    loads later; LOADING until then
//   MEMORY      DMUI_MemoryImageDescriptor  loads later; LOADING until then
//   D3D11_VIEW  DMUI_D3D11ImageDescriptor   ready at once
typedef uint32_t DMUI_ImageKind;

#define DMUI_IMAGE_KIND_PIXELS 1u
#define DMUI_IMAGE_KIND_FILE 2u
#define DMUI_IMAGE_KIND_MEMORY 3u
#define DMUI_IMAGE_KIND_D3D11_VIEW 4u

typedef uint32_t DMUI_ImageStatus;

#define DMUI_IMAGE_STATUS_READY 0u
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
#define DMUI_OVERLAY_ANCHOR_FREE 4u
// offset is the window's top-left in unscaled screen pixels.
#define DMUI_OVERLAY_ANCHOR_SCREEN_POSITION 5u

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
#define DMUI_DIALOG_EVENT_SUBMITTED 1u
#define DMUI_DIALOG_EVENT_CANCELLED 2u
#define DMUI_DIALOG_EVENT_COMPLETED 3u

typedef uint32_t DMUI_ExternalTargetKind;

#define DMUI_EXTERNAL_TARGET_NONE 0u
#define DMUI_EXTERNAL_TARGET_URI 1u
#define DMUI_EXTERNAL_TARGET_FILE 2u
#define DMUI_EXTERNAL_TARGET_DIRECTORY 3u
#define DMUI_EXTERNAL_TARGET_VIRTUAL_FILE 4u
#define DMUI_EXTERNAL_TARGET_VIRTUAL_FILE_PARENT 5u

typedef uint32_t DMUI_LinkAction;

#define DMUI_LINK_ACTION_COPY_TARGET 0u
#define DMUI_LINK_ACTION_OPEN_EXTERNAL 1u

#if defined(_MSC_VER)
#pragma pack(push, 8)
#endif

// By-value types. These never change, so they carry no structSize.

typedef struct DMUI_Vec2
{
	float x;
	float y;
} DMUI_Vec2;

// One cell of a layout. FIT is as large as its content. FILL shares what is
// left by the weight in value; zero means 1. UNITS is value units. Pieces fill
// a FILL or UNITS cell. New cell behavior arrives as a new kind.
typedef struct DMUI_LayoutCell
{
	DMUI_LayoutCellKind kind;
	float value;
} DMUI_LayoutCell;

// Where a floating window opens: its pivot (0..1 of its size) sits at position,
// in screen pixels. A pivot of {0, 0} anchors the top-left.
typedef struct DMUI_Placement
{
	DMUI_Vec2 position;
	DMUI_Vec2 pivot;
} DMUI_Placement;

// The member that matches the type: i for signed integers, u for unsigned
// integers, f for FLOAT and DOUBLE.
typedef union DMUI_NumericValue
{
	int64_t i;
	uint64_t u;
	double f;
} DMUI_NumericValue;

// Callbacks.

typedef struct DMUI_HostReadyInfo
{
	uint32_t structSize;
	uint32_t abiMajor;
} DMUI_HostReadyInfo;

typedef struct DMUI_PageActivityInfo
{
	uint32_t structSize;
	DMUI_PageActivityKind kind;
	DMUI_PageHandle previousPage;
	DMUI_PageHandle activePage;
} DMUI_PageActivityInfo;

typedef struct DMUI_ActionEvent
{
	uint32_t structSize;
	DMUI_ActionEventKind kind;
	DMUI_ActionHandle action;
	DMUI_ActionSource source;
} DMUI_ActionEvent;

typedef void (DMUI_CALL *DMUI_HostReadyCallback)(
	const DMUI_HostReadyInfo* info,
	void* userData);
typedef void (DMUI_CALL *DMUI_HostUnavailableCallback)(
	DMUI_UnavailableReason reason,
	void* userData);
typedef DMUI_Result (DMUI_CALL *DMUI_PageDrawCallback)(void* userData);
typedef void (DMUI_CALL *DMUI_PageActivityCallback)(
	const DMUI_PageActivityInfo* info,
	void* userData);
// Frame callbacks run on the render thread and cannot be unregistered.
typedef void (DMUI_CALL *DMUI_FrameCallback)(void* userData);
// Action callbacks run on the render thread, beside frame observers, and must
// return promptly. Events dispatch in order through one queue and are never
// collapsed. Key repeat is coalesced, so one physical press is one PRESSED and
// one RELEASED; a toolbar button sends PRESSED only. On overflow the queue
// drops whole press and release pairs. A result other than OK quarantines the
// action. A callback may unregister its own action; otherwise the client keeps
// userData valid until unregisterAction returns.
typedef DMUI_Result (DMUI_CALL *DMUI_ActionCallback)(
	const DMUI_ActionEvent* event,
	void* userData);

// The callback is valid only for the active draw call and is nonreentrant.
// It must not issue drawing calls. On success it returns writable storage of at
// least minimumCapacity bytes while preserving the prior bytes. On failure the
// previous allocation and the input data and capacity stay valid and unchanged.
typedef DMUI_Result (DMUI_CALL *DMUI_ResizeTextBufferFn)(
	void* userData,
	size_t minimumCapacity,
	char** data,
	size_t* capacity) DMUI_NOEXCEPT;

// Registration.

typedef struct DMUI_ClientDescriptor
{
	uint32_t structSize;
	uint32_t version;
	const char* id;
	const char* displayName;
	DMUI_HostReadyCallback onHostReady;
	DMUI_HostUnavailableCallback onHostUnavailable;
	void* userData;
	const char* icon;
	const char* bridgeSourceLabel;
	DMUI_ClientCapabilities capabilities;
	DMUI_ClientOrigin origin;
} DMUI_ClientDescriptor;

typedef struct DMUI_CategoryDescriptor
{
	uint32_t structSize;
	int32_t sortKey;
	const char* id;
	const char* displayName;
	const char* icon;
} DMUI_CategoryDescriptor;

// A null or empty categoryId leaves the page uncategorized; any other must
// already be registered for this client.
typedef struct DMUI_PageDescriptor
{
	uint32_t structSize;
	DMUI_PageKind kind;
	const char* id;
	const char* displayName;
	const char* categoryId;
	const char* summary;
	const char* icon;
	DMUI_PageDrawCallback draw;
	void* userData;
	int32_t sortKey;
} DMUI_PageDescriptor;

// One command a player can trigger. id is dotted ("mymod.toggle") and unique
// across all clients, since saved bindings key on it. Without a flag the action
// is reachable only from search. suggestedChord and contextPolicy apply to a
// BINDABLE action; a disabled action stays on the toolbar greyed, and a key
// held while it is disabled still gets its release.
typedef struct DMUI_ActionDescriptor
{
	uint32_t structSize;
	DMUI_ActionFlags flags;
	const char* id;
	const char* displayName;
	const char* icon;
	const char* tooltip;
	const char* suggestedChord;
	DMUI_ActionCallback callback;
	void* userData;
	int32_t sortKey;
	DMUI_ActionContextPolicy contextPolicy;
} DMUI_ActionDescriptor;

typedef struct DMUI_ActionBindingInfo
{
	uint32_t structSize;
	DMUI_ActionBindingState state;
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

// Text.

// capacity includes the terminating NUL and must be in [1, INT_MAX]. data must
// be NUL-terminated within capacity. A null resize callback makes the buffer
// fixed-capacity, which bounds new input; otherwise the host may request
// same-frame growth. The host keeps no pointer after the call.
typedef struct DMUI_TextBuffer
{
	uint32_t structSize;
	char* data;
	size_t capacity;
	DMUI_ResizeTextBufferFn resize;
	void* userData;
} DMUI_TextBuffer;

// One styled byte range of the UTF-8 text a call carries. Spans are sorted by
// offset, never overlap, and begin and end on UTF-8 boundaries inside the text.
// Text outside every span draws with defaults. A background tone other than
// INHERIT fills translucently. CUSTOM_FOREGROUND and CUSTOM_BACKGROUND select
// foregroundColor and backgroundColor instead of the tone. INTERACTIVE makes a
// text view range hoverable and clickable and reports userId with its events.
// HAS_ROLE selects role. Each consumer takes a subset: text rejects
// INTERACTIVE; a text view and a text input reject HAS_ROLE, where BOLD and
// ITALIC pick the monospace role's faces; a text input also rejects INTERACTIVE.
typedef struct DMUI_TextSpan
{
	uint32_t structSize;
	DMUI_TextSpanFlags flags;
	size_t offset;
	size_t length;
	DMUI_Tone foreground;
	DMUI_Tone background;
	uint32_t foregroundColor;
	uint32_t backgroundColor;
	DMUI_FontRole role;
	uint64_t userId;
} DMUI_TextSpan;

// WRAP breaks lines at the cell's edge, and align then applies to each line.
// BULLET draws a bullet and indents the text. tone colors text outside every
// span, and fills a BADGE.
typedef struct DMUI_TextOptions
{
	uint32_t structSize;
	DMUI_TextOptionFlags flags;
	DMUI_TextAlign align;
	DMUI_TextStyle style;
	DMUI_Tone tone;
} DMUI_TextOptions;

// Called by textInput after this frame's edits and before the text is drawn,
// on the render thread and nonreentrantly, with the current text. It must not
// issue drawing calls. On success it returns spans over that text that stay
// valid until textInput returns. Any other result, or invalid spans, makes
// textInput return that failure after drawing the text unstyled.
typedef DMUI_Result (DMUI_CALL *DMUI_TextStyleFn)(
	void* userData,
	const char* text,
	size_t length,
	const DMUI_TextSpan** spans,
	size_t* count) DMUI_NOEXCEPT;

// hint is null or empty for none. SEARCH draws the host search frame. maxBytes
// limits the text length; zero is unlimited. lines of zero or one is a single
// line; more makes the input that many lines tall, with no hint and no history
// or completion keys. cursor applies with RELOAD. A non-null styleSpans colors
// the text; it needs a single line and draws in the monospace role so advances
// match the caret.
typedef struct DMUI_TextInputOptions
{
	uint32_t structSize;
	DMUI_TextInputStyle style;
	const char* hint;
	size_t cursor;
	DMUI_TextInputFlags flags;
	uint32_t maxBytes;
	uint32_t lines;
	DMUI_TextStyleFn styleSpans;
	void* styleUserData;
} DMUI_TextInputOptions;

// Rewritten by every textInput call. Offsets are UTF-8 bytes; they and the
// caret are zero while the input is inactive. caretPosition is in screen pixels.
typedef struct DMUI_TextInputState
{
	uint32_t structSize;
	DMUI_TextInputEvents events;
	uint32_t active;
	float lineHeight;
	size_t cursor;
	size_t selectionStart;
	size_t selectionEnd;
	DMUI_Vec2 caretPosition;
} DMUI_TextInputState;

// text is immutable UTF-8 without embedded NUL bytes. lineOffsets holds every
// line start, beginning with zero; a final textLength offset is a trailing
// blank line. Match offsets are sorted, may overlap, and share matchByteLength.
// Spans may cross lines and may be INTERACTIVE. firstLineNumber is the absolute
// index of line 0, so a caller that trims front lines raises it by the number
// removed and the reader keeps their place. FOLLOW_TAIL keeps the view pinned
// to the end only while it is scrolled to the end. SELECTABLE lets the pointer
// select text and copy it. A revision must change whenever its borrowed content
// changes. heightUnits of zero fills a fill cell, or shows every line outside one.
typedef struct DMUI_TextViewDescriptor
{
	uint32_t structSize;
	DMUI_TextViewFlags flags;
	const char* id;
	const char* text;
	size_t textLength;
	const size_t* lineOffsets;
	size_t lineCount;
	const size_t* matchByteOffsets;
	size_t matchCount;
	size_t matchByteLength;
	const DMUI_TextSpan* spans;
	size_t spanCount;
	uint64_t contentRevision;
	uint64_t matchRevision;
	uint64_t spanRevision;
	uint64_t firstLineNumber;
	float heightUnits;
} DMUI_TextViewDescriptor;

// The client keeps this between frames. activeMatch and revealByteOffset use
// DMUI_TEXT_VIEW_NO_OFFSET for no value. revealByteOffset and scrollCommand are
// one-shot requests, reset by a successful draw. Stale revisions reset the
// state to no active match and no reveal. Every draw rewrites the outputs:
// atBottom while the view shows its end, this frame's events, and the span they
// name (spanIndex is DMUI_TEXT_VIEW_NO_OFFSET and userId zero without one).
typedef struct DMUI_TextViewState
{
	uint32_t structSize;
	DMUI_TextViewScrollCommand scrollCommand;
	uint64_t contentRevision;
	uint64_t matchRevision;
	size_t activeMatch;
	size_t revealByteOffset;
	size_t spanIndex;
	uint64_t userId;
	uint32_t atBottom;
	DMUI_TextViewEvents events;
} DMUI_TextViewState;

// Rows and sections.

// id is required. label is required for LABEL_VALUE. FULL_SPAN with no label
// gives the client the whole row.
typedef struct DMUI_FieldDescriptor
{
	uint32_t structSize;
	DMUI_FieldLayout layout;
	const char* id;
	const char* label;
	const char* description;
	DMUI_FieldFlags flags;
} DMUI_FieldDescriptor;

// Copied by the host and kept until the current field ends. A null or empty
// message clears feedback already given for that field.
typedef struct DMUI_FieldFeedback
{
	uint32_t structSize;
	DMUI_Severity severity;
	const char* message;
} DMUI_FieldFeedback;

// One section a declared field sits under, outermost first. The title is what
// search results show for a page that has not been drawn yet.
typedef struct DMUI_FieldSection
{
	uint32_t structSize;
	const char* id;
	const char* title;
} DMUI_FieldSection;

// One field, declared once and placed by id with field(). Everything pointed to
// is copied, nested option and preset arrays included. descriptor is the kind's
// descriptor (see DMUI_FieldKind); its range is how far the control reaches,
// and the accepted range bounds every NUMERIC or VECTOR value. searchWords are
// matched by search and never shown.
typedef struct DMUI_FieldDeclaration
{
	uint32_t structSize;
	DMUI_FieldKind kind;
	const char* id;
	const char* label;
	const char* help;
	const char* pageId;
	const DMUI_FieldSection* sections;
	const char* searchWords;
	const void* descriptor;
	const char* defaultText;
	uint32_t sectionCount;
	DMUI_FieldDeclarationFlags flags;
	DMUI_NumericValue acceptedMinimum;
	DMUI_NumericValue acceptedMaximum;
} DMUI_FieldDeclaration;

// Optional overrides for one placement; null and zero keep the declaration.
// descriptor is a descriptor of the declared kind used for this frame, for a
// different control style, other choice options, or a changing range. In a
// layout or table cell a field draws compact: its label with the control.
typedef struct DMUI_FieldOptions
{
	uint32_t structSize;
	DMUI_FieldOptionFlags flags;
	const char* label;
	const void* descriptor;
	const DMUI_FieldFeedback* feedback;
} DMUI_FieldOptions;

// reset is set when the row's Reset wrote the default back into the value.
typedef struct DMUI_FieldResult
{
	uint32_t structSize;
	uint32_t changed;
	uint32_t completed;
	uint32_t reset;
} DMUI_FieldResult;

// id scopes the section and is required. A section with no title and no icon is
// just a rule. HAS_COUNT appends "(count)" to the title.
typedef struct DMUI_SectionDescriptor
{
	uint32_t structSize;
	DMUI_SectionFlags flags;
	const char* id;
	const char* title;
	const char* icon;
	uint32_t count;
} DMUI_SectionDescriptor;

// Controls. No control draws a label; a field does. Every result reports the
// value after this frame's edit, changed on a frame it differs from the input,
// and completed on the frame an edit ends.

// label is optional text beside the box that toggles it too.
typedef struct DMUI_ToggleDescriptor
{
	uint32_t structSize;
	uint32_t value;
	const char* id;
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
// representable in type. SLIDER needs both bounds; a reversed pair is swapped.
// CLAMP keeps every result inside the bounds present. HAS_STEP snaps every edit
// to stepOrigin + n * step, with a positive step. format is printf-style with
// exactly one conversion (f F e E g G for FLOAT and DOUBLE, d i u x X for
// integers), may have literal text around it, and uses %% for a percent sign;
// null uses the type's default. unit is appended literally. At most 63 bytes of
// format and 31 of unit. dragSpeed applies to DRAG; zero uses 1 for integers
// and 0.01 for FLOAT and DOUBLE.
typedef struct DMUI_NumericDescriptor
{
	uint32_t structSize;
	DMUI_NumericType type;
	const char* id;
	const char* format;
	const char* unit;
	DMUI_NumericPresentation presentation;
	DMUI_NumericFlags flags;
	DMUI_NumericValue value;
	DMUI_NumericValue minimum;
	DMUI_NumericValue maximum;
	DMUI_NumericValue step;
	DMUI_NumericValue stepOrigin;
	float dragSpeed;
} DMUI_NumericDescriptor;

typedef struct DMUI_NumericResult
{
	uint32_t structSize;
	uint32_t changed;
	uint32_t completed;
	DMUI_NumericValue value;
} DMUI_NumericResult;

// componentCount (2 to 4) inputs of one type in equal cells. Bounds, step,
// format, unit, and CLAMP follow DMUI_NumericDescriptor for every component.
typedef struct DMUI_VectorDescriptor
{
	uint32_t structSize;
	DMUI_NumericType type;
	const char* id;
	const char* format;
	const char* unit;
	DMUI_NumericFlags flags;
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

// description is the option's tooltip. A disabled option shows but cannot be
// chosen.
typedef struct DMUI_ChoiceOption
{
	uint32_t structSize;
	uint32_t enabled;
	const char* label;
	const char* description;
} DMUI_ChoiceOption;

// selected is an index into options; any other value is unmatched, shows
// unmatchedLabel, and leaves the caller's value alone. Without options the
// control is disabled.
typedef struct DMUI_ChoiceDescriptor
{
	uint32_t structSize;
	uint32_t optionCount;
	const char* id;
	const DMUI_ChoiceOption* options;
	const char* unmatchedLabel;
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

// A swatch of a color edit. description is its tooltip, null for none.
typedef struct DMUI_ColorPreset
{
	uint32_t structSize;
	uint32_t rgba;
	const char* name;
	const char* description;
} DMUI_ColorPreset;

// The RGB(A) inputs with their picker, then the presets as swatches under an
// optional label. Without ALPHA the alpha byte passes through unchanged, also
// when a swatch is chosen. At most DMUI_COLOR_EDIT_MAX_PRESETS presets.
typedef struct DMUI_ColorEditDescriptor
{
	uint32_t structSize;
	uint32_t presetCount;
	const char* id;
	const DMUI_ColorPreset* presets;
	const char* presetsLabel;
	uint32_t rgba;
	DMUI_ColorEditFlags flags;
} DMUI_ColorEditDescriptor;

typedef struct DMUI_ColorEditResult
{
	uint32_t structSize;
	uint32_t rgba;
	uint32_t changed;
	uint32_t completed;
} DMUI_ColorEditResult;

// Pressing the control captures the next chord of the slot, released together;
// Escape or the controller B button cancels. binding is a chord such as
// "Ctrl+F5"; null, empty, or "none" is unbound, and an unrecognized one shows
// as invalid. A non-empty displayText replaces the formatted binding, for a
// client whose bindings are not host chords. details leads the tooltip. warning
// explains a conflict or an invalid binding and tints the control. ALLOW_CLEAR
// adds an unbind button while bound. READ_ONLY shows the binding and captures
// nothing.
typedef struct DMUI_KeyCaptureDescriptor
{
	uint32_t structSize;
	DMUI_KeyCaptureSlot slot;
	const char* id;
	const char* binding;
	const char* displayText;
	const char* details;
	const char* warning;
	DMUI_KeyCaptureFlags flags;
} DMUI_KeyCaptureDescriptor;

// chord holds the new binding on the frame changed is set, "none" when
// cleared, and is empty otherwise. The client stores it; binding an action is
// separate.
typedef struct DMUI_KeyCaptureResult
{
	uint32_t structSize;
	uint32_t changed;
	uint32_t completed;
	char chord[DMUI_KEY_CHORD_CAPACITY];
} DMUI_KeyCaptureResult;

// One row per item with a remove button, then an input that adds. The caller
// owns the list and applies each event. maxBytes limits a new item; zero is
// unlimited.
typedef struct DMUI_StringListDescriptor
{
	uint32_t structSize;
	uint32_t itemCount;
	const char* id;
	const char* const* items;
	const char* addHint;
	uint32_t maxBytes;
} DMUI_StringListDescriptor;

// ADDED carries the new text in added, owned by the host until the next
// drawing call. REMOVED carries the removed item's index.
typedef struct DMUI_StringListResult
{
	uint32_t structSize;
	DMUI_StringListEvent event;
	const char* added;
	uint32_t index;
} DMUI_StringListResult;

// Pieces.

// The item id is id, or label when id is null or empty; one is required. The
// tooltip also shows while the button is disabled.
typedef struct DMUI_ButtonDescriptor
{
	uint32_t structSize;
	uint32_t enabled;
	const char* id;
	const char* label;
	const char* icon;
	const char* tooltip;
	DMUI_ButtonStyle style;
} DMUI_ButtonDescriptor;

// Empty today; here so a selectable can gain options without a new call.
typedef struct DMUI_SelectableOptions
{
	uint32_t structSize;
} DMUI_SelectableOptions;

typedef struct DMUI_ProgressBarOptions
{
	uint32_t structSize;
	DMUI_Tone tone;
	const char* overlayText;
} DMUI_ProgressBarOptions;

// An indeterminate busy indicator. sizeUnits of zero is the line height.
typedef struct DMUI_SpinnerDescriptor
{
	uint32_t structSize;
	float sizeUnits;
	const char* id;
} DMUI_SpinnerDescriptor;

// An image fits its cell and keeps its shape. heightUnits of zero uses the
// image's own height. uv1 of {0, 0} means {1, 1}. tint of zero is no tint.
typedef struct DMUI_ImageDrawOptions
{
	uint32_t structSize;
	uint32_t tint;
	DMUI_Vec2 uv0;
	DMUI_Vec2 uv1;
	float heightUnits;
} DMUI_ImageDrawOptions;

typedef struct DMUI_PlotReferenceLine
{
	uint32_t structSize;
	float value;
	uint32_t color;
} DMUI_PlotReferenceLine;

// samples is a ring read from sampleOffset. tone colors the line. heightUnits
// of zero uses the host default.
typedef struct DMUI_PlotDescriptor
{
	uint32_t structSize;
	uint32_t sampleCount;
	const float* samples;
	const char* overlayText;
	const DMUI_PlotReferenceLine* referenceLines;
	uint32_t sampleOffset;
	uint32_t referenceLineCount;
	float scaleMinimum;
	float scaleMaximum;
	float heightUnits;
	DMUI_Tone tone;
} DMUI_PlotDescriptor;

// With no application, the OS-associated handler opens target; arguments and
// workingDirectory are then invalid. An explicit application must be an
// absolute executable path. Its argv is application, the arguments, then target
// when targetKind is not NONE. No shell interpreter or placeholder expansion
// runs. Success means process creation or OS dispatch was accepted.
typedef struct DMUI_ExternalOpenDescriptor
{
	uint32_t structSize;
	DMUI_ExternalTargetKind targetKind;
	const char* target;
	const char* application;
	const char* const* arguments;
	const char* workingDirectory;
	uint32_t argumentCount;
} DMUI_ExternalOpenDescriptor;

// COPY_TARGET copies external.target; OPEN_EXTERNAL dispatches the same
// descriptor through openExternal. The tooltip is a non-empty note, otherwise
// the target.
typedef struct DMUI_LinkDescriptor
{
	uint32_t structSize;
	uint32_t enabled;
	const char* label;
	const char* note;
	const char* icon;
	const DMUI_ExternalOpenDescriptor* external;
	DMUI_LinkAction action;
} DMUI_LinkDescriptor;

// The host keeps each entry's open state by id.
typedef struct DMUI_FaqEntry
{
	uint32_t structSize;
	const char* id;
	const char* question;
	const char* answer;
} DMUI_FaqEntry;

// Width is the cell's. heightUnits of zero fits the content, or fills a fill
// cell of a vertical layout. On a line, panels stretch to the line's height.
typedef struct DMUI_PanelDescriptor
{
	uint32_t structSize;
	DMUI_PanelFlags flags;
	const char* id;
	float heightUnits;
} DMUI_PanelDescriptor;

// Layout and table.

// HORIZONTAL cells sit side by side; cells past the last start a new line, and
// cells that do not fit wrap. VERTICAL cells stack, exactly the cells declared,
// and fill cells share the height left in the page, a panel with a height, or
// an outer fill cell. A vertical layout with a fill cell takes the rest of the
// visible page, so what belongs under it goes inside it as a fit cell.
typedef struct DMUI_LayoutDescriptor
{
	uint32_t structSize;
	DMUI_LayoutDirection direction;
	const char* id;
	const DMUI_LayoutCell* cells;
	uint32_t cellCount;
} DMUI_LayoutDescriptor;

// A header label and the cell every row gets in this column.
typedef struct DMUI_TableColumn
{
	uint32_t structSize;
	DMUI_TableColumnFlags flags;
	const char* label;
	DMUI_LayoutCell cell;
} DMUI_TableColumn;

// A table is a layout with a header row: draw its cells with nextCell. rowCount
// lets the host report which rows are on screen; zero means the caller draws
// every row. heightUnits scrolls the rows under a frozen header; zero shows
// every row, or fills a fill cell of a vertical layout.
typedef struct DMUI_TableDescriptor
{
	uint32_t structSize;
	DMUI_TableFlags flags;
	const char* id;
	const DMUI_TableColumn* columns;
	uint32_t columnCount;
	uint32_t rowCount;
	float heightUnits;
} DMUI_TableDescriptor;

// Draw rows firstRow up to, not including, lastRow, every column of each.
// sortColumn is DMUI_TABLE_NO_SORT when unsorted; sortChanged is set on the
// frame the order changes.
typedef struct DMUI_TableResult
{
	uint32_t structSize;
	uint32_t firstRow;
	uint32_t lastRow;
	uint32_t sortColumn;
	uint32_t sortDescending;
	uint32_t sortChanged;
} DMUI_TableResult;

// background fills a table cell; zero draws none.
typedef struct DMUI_CellOptions
{
	uint32_t structSize;
	uint32_t background;
} DMUI_CellOptions;

// Tooltip and popup. A null placement opens at the last piece drawn.

typedef struct DMUI_TooltipOptions
{
	uint32_t structSize;
	const DMUI_Placement* placement;
} DMUI_TooltipOptions;

typedef struct DMUI_PopupDescriptor
{
	uint32_t structSize;
	const char* id;
	const DMUI_Placement* placement;
} DMUI_PopupDescriptor;

// Empty today; here so the hover question can gain options without a new call.
typedef struct DMUI_HoverOptions
{
	uint32_t structSize;
} DMUI_HoverOptions;

// Questions.

// fontSize and frameHeight are the current font's, in pixels. unit is the body
// font's height, the size every "units" value is measured in.
typedef struct DMUI_StyleMetrics
{
	uint32_t structSize;
	float fontSize;
	float frameHeight;
	float unit;
	float alpha;
	float frameRounding;
} DMUI_StyleMetrics;

// Resolved colors of the active theme, for drawing.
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
} DMUI_ThemeTokens;

// Zero unless the drawing page owns the pointer. Positions are screen pixels.
typedef struct DMUI_PointerState
{
	uint32_t structSize;
	uint32_t active;
	uint32_t captured;
	DMUI_PointerButtons down;
	DMUI_PointerButtons pressed;
	DMUI_PointerButtons released;
	DMUI_Vec2 position;
	DMUI_Vec2 viewport;
	DMUI_Vec2 wheel;
} DMUI_PointerState;

typedef struct DMUI_TimeInfo
{
	uint32_t structSize;
	float deltaSeconds;
	double seconds;
} DMUI_TimeInfo;

// Drawing.

// Reserves a box the width of the cell and heightUnits tall for draw(). The
// result's rectangle is in screen pixels.
typedef struct DMUI_CanvasDescriptor
{
	uint32_t structSize;
	DMUI_CanvasFlags flags;
	const char* id;
	float heightUnits;
} DMUI_CanvasDescriptor;

typedef struct DMUI_CanvasResult
{
	uint32_t structSize;
	uint32_t hovered;
	uint32_t pressed;
	uint32_t held;
	uint32_t focused;
	DMUI_Vec2 min;
	DMUI_Vec2 max;
} DMUI_CanvasResult;

// draw() takes a buffer of commands laid end to end. Each begins with this
// header; size is the whole command in bytes, a multiple of 8, with any points
// or text placed right after the command's struct. The host checks the whole
// buffer before drawing any of it, and clips pushed in a call are popped in it.
// Positions are screen pixels and colors are packed 0xRRGGBBAA.
typedef struct DMUI_DrawCommand
{
	DMUI_DrawCommandKind kind;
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

// RECT and RECT_FILLED; a filled rectangle ignores thickness.
typedef struct DMUI_DrawRect
{
	DMUI_DrawCommand command;
	DMUI_Vec2 min;
	DMUI_Vec2 max;
	uint32_t color;
	float rounding;
	float thickness;
} DMUI_DrawRect;

// CIRCLE and CIRCLE_FILLED. segments of zero lets the host choose.
typedef struct DMUI_DrawCircle
{
	DMUI_DrawCommand command;
	DMUI_Vec2 center;
	float radius;
	uint32_t color;
	uint32_t segments;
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
	float thickness;
} DMUI_DrawTriangle;

// A cubic curve from p1 to p4. segments of zero lets the host choose.
typedef struct DMUI_DrawBezier
{
	DMUI_DrawCommand command;
	DMUI_Vec2 p1;
	DMUI_Vec2 p2;
	DMUI_Vec2 p3;
	DMUI_Vec2 p4;
	uint32_t color;
	float thickness;
	uint32_t segments;
} DMUI_DrawBezier;

// POLYLINE and POLYGON_FILLED, followed by pointCount DMUI_Vec2 points. A
// filled polygon may be concave and ignores thickness and closed.
typedef struct DMUI_DrawPath
{
	DMUI_DrawCommand command;
	uint32_t color;
	float thickness;
	uint32_t closed;
	uint32_t pointCount;
} DMUI_DrawPath;

// Followed by textLength bytes of UTF-8. fontSize of zero is the current size.
typedef struct DMUI_DrawText
{
	DMUI_DrawCommand command;
	DMUI_Vec2 position;
	uint32_t color;
	float fontSize;
	uint32_t textLength;
} DMUI_DrawText;

// uv1 of {0, 0} means {1, 1}. tint of zero is no tint.
typedef struct DMUI_DrawImage
{
	DMUI_DrawCommand command;
	DMUI_ImageHandle image;
	DMUI_Vec2 min;
	DMUI_Vec2 max;
	DMUI_Vec2 uv0;
	DMUI_Vec2 uv1;
	uint32_t tint;
} DMUI_DrawImage;

// POP_CLIP is the bare DMUI_DrawCommand header.
typedef struct DMUI_DrawPushClip
{
	DMUI_DrawCommand command;
	DMUI_Vec2 min;
	DMUI_Vec2 max;
	uint32_t intersectWithCurrent;
} DMUI_DrawPushClip;

// The raw Dear ImGui hatch. The client builds its own copy of Dear ImGui at
// the host's exact commit and sends what IMGUI_CHECKVERSION compares. On a
// match the host hands over its context and allocator; on any difference it
// returns DMUI_RESULT_IMGUI_MISMATCH and tells the player. The host promises
// nothing about what the client draws with it.
typedef void* (DMUI_CALL *DMUI_ImGuiAllocateFn)(size_t size, void* userData);
typedef void (DMUI_CALL *DMUI_ImGuiFreeFn)(void* pointer, void* userData);

typedef struct DMUI_ImGuiRequest
{
	uint32_t structSize;
	uint32_t ioSize;
	const char* version;
	const char* commit;
	uint32_t styleSize;
	uint32_t vec2Size;
	uint32_t vec4Size;
	uint32_t drawVertSize;
	uint32_t drawIdxSize;
} DMUI_ImGuiRequest;

typedef struct DMUI_ImGuiAccess
{
	uint32_t structSize;
	void* context;
	DMUI_ImGuiAllocateFn allocate;
	DMUI_ImGuiFreeFn free;
	void* allocatorUserData;
} DMUI_ImGuiAccess;

// Telling the user.

// Any thread, including during client loading. Strings are copied and matching
// reports are aggregated. scope and detail are optional.
typedef struct DMUI_DiagnosticDescriptor
{
	uint32_t structSize;
	DMUI_Severity severity;
	const char* scope;
	const char* summary;
	const char* detail;
} DMUI_DiagnosticDescriptor;

// Strings are copied: a required message (1024 bytes) and an optional title
// (256 bytes). durationMilliseconds of zero selects the host default.
typedef struct DMUI_NotificationDescriptor
{
	uint32_t structSize;
	DMUI_Severity severity;
	const char* message;
	const char* title;
	uint32_t durationMilliseconds;
} DMUI_NotificationDescriptor;

typedef struct DMUI_DialogDescriptor
{
	uint32_t structSize;
	DMUI_DialogKind kind;
	const char* title;
	const char* body;
	const char* acceptLabel;
	const char* cancelLabel;
	const char* hint;
	const char* initialText;
	uint32_t maximumTextBytes;
} DMUI_DialogDescriptor;

typedef struct DMUI_DialogEvent
{
	uint32_t structSize;
	DMUI_DialogEventKind kind;
	uint64_t submissionId;
	uint32_t requiredTextCapacity;
} DMUI_DialogEvent;

// Images.

// The host reads every referenced pixel byte before returning and performs no
// alpha premultiplication or color-space conversion. rowPitch must cover
// width * 4 bytes. accessibleByteCount must cover
// (height - 1) * rowPitch + width * 4; final-row padding need not be accessible.
typedef struct DMUI_ImageDescriptor
{
	uint32_t structSize;
	uint32_t width;
	uint32_t height;
	DMUI_PixelFormat pixelFormat;
	uint64_t rowPitch;
	uint64_t accessibleByteCount;
	const void* pixels;
} DMUI_ImageDescriptor;

typedef struct DMUI_FileImageDescriptor
{
	uint32_t structSize;
	const char* utf8Path;
} DMUI_FileImageDescriptor;

// An encoded image file in memory. The host copies the bytes before returning.
typedef struct DMUI_MemoryImageDescriptor
{
	uint32_t structSize;
	const void* bytes;
	size_t byteCount;
} DMUI_MemoryImageDescriptor;

// shaderResourceView must be a live ID3D11ShaderResourceView for the call. The
// host keeps its own COM reference on success.
typedef struct DMUI_D3D11ImageDescriptor
{
	uint32_t structSize;
	uint32_t contentWidth;
	uint32_t contentHeight;
	void* shaderResourceView;
} DMUI_D3D11ImageDescriptor;

typedef struct DMUI_ImageInfo
{
	uint32_t structSize;
	DMUI_ImageStatus status;
	DMUI_Result failure;
	uint32_t contentWidth;
	uint32_t contentHeight;
	uint64_t deviceGeneration;
} DMUI_ImageInfo;

// Overlays. An overlay is placed on the screen, so these are pixels.

// size applies once when it changes; zero uses the minimum size or fits.
typedef struct DMUI_ManagedOverlayOptions
{
	uint32_t structSize;
	DMUI_OverlayAnchor anchor;
	DMUI_Vec2 offset;
	DMUI_Vec2 size;
	DMUI_Vec2 minimumSize;
	DMUI_Vec2 maximumSize;
	float opacity;
	float contentScale;
	uint32_t backgroundVisible;
	uint32_t borderVisible;
	uint32_t allowArrangement;
} DMUI_ManagedOverlayOptions;

typedef struct DMUI_OverlayInfo
{
	uint32_t structSize;
	DMUI_OverlayAnchor anchor;
	DMUI_Vec2 offset;
	DMUI_Vec2 position;
	DMUI_Vec2 size;
	uint64_t changeGeneration;
	uint32_t arrangementCompleted;
	uint32_t visible;
	uint32_t focused;
	DMUI_OverlayFocusEndReason focusEndReason;
	uint64_t focusGeneration;
} DMUI_OverlayInfo;

// Services.

// Null and empty are equivalent. explicitName is limited to 128 bytes and each
// metadata string to 256.
typedef struct DMUI_IconResolutionRequest
{
	uint32_t structSize;
	const char* explicitName;
	const char* primaryMetadata;
	const char* secondaryMetadata;
} DMUI_IconResolutionRequest;

// Host table.

typedef struct DMUI_UIAPI DMUI_UIAPI;

typedef DMUI_Result (DMUI_CALL *DMUI_RegisterClientFn)(
	const DMUI_ClientDescriptor* descriptor,
	DMUI_ClientHandle* client) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_RegisterCategoryFn)(
	DMUI_ClientHandle client,
	const DMUI_CategoryDescriptor* descriptor) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_RegisterPageFn)(
	DMUI_ClientHandle client,
	const DMUI_PageDescriptor* descriptor,
	DMUI_PageHandle* page) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_GetStateFn)(
	DMUI_HostStateInfo* state) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_SelectPageFn)(
	DMUI_ClientHandle client,
	DMUI_PageHandle page) DMUI_NOEXCEPT;
// A plain switch per page, not a count. Turning it off also ends the page's
// overlay focus.
typedef DMUI_Result (DMUI_CALL *DMUI_SetFrameDemandFn)(
	DMUI_ClientHandle client,
	DMUI_PageHandle page,
	uint32_t demanded) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_RegisterFrameObserverFn)(
	DMUI_ClientHandle client,
	const DMUI_FrameObserverDescriptor* descriptor,
	DMUI_FrameObserverHandle* observer) DMUI_NOEXCEPT;
// Process-lifetime; invoked during shell drawing on the render thread.
typedef DMUI_Result (DMUI_CALL *DMUI_RegisterPageActivityObserverFn)(
	DMUI_ClientHandle client,
	const DMUI_PageActivityObserverDescriptor* descriptor,
	DMUI_PageActivityObserverHandle* observer) DMUI_NOEXCEPT;
// Replaces the client's whole list in one step. Any thread, any time; text is
// translated once the game language is known. The list feeds search across
// pages, so a field is found before its page has ever been drawn.
typedef DMUI_Result (DMUI_CALL *DMUI_DeclareFieldsFn)(
	DMUI_ClientHandle client,
	const DMUI_FieldDeclaration* fields,
	uint32_t count) DMUI_NOEXCEPT;
// Opens the page, opens the sections that hold the row, scrolls to it, and
// highlights it. fieldId is a declared field's id or a hand-written row's.
// Needs the host ready; the request waits for the page to draw and is dropped
// when the player changes page first.
typedef DMUI_Result (DMUI_CALL *DMUI_RevealFieldFn)(
	DMUI_ClientHandle client,
	DMUI_PageHandle page,
	const char* fieldId) DMUI_NOEXCEPT;
// Any thread.
typedef DMUI_Result (DMUI_CALL *DMUI_RegisterActionFn)(
	DMUI_ClientHandle client,
	const DMUI_ActionDescriptor* descriptor,
	DMUI_ActionHandle* action) DMUI_NOEXCEPT;
// Render thread only, so no callback is in flight when it returns, and none
// runs after. A saved binding is kept and reapplied if the id registers again.
typedef DMUI_Result (DMUI_CALL *DMUI_UnregisterActionFn)(
	DMUI_ClientHandle client,
	DMUI_ActionHandle action) DMUI_NOEXCEPT;
// Any thread. Actions start enabled.
typedef DMUI_Result (DMUI_CALL *DMUI_SetActionEnabledFn)(
	DMUI_ClientHandle client,
	DMUI_ActionHandle action,
	uint32_t enabled) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_GetActionBindingFn)(
	DMUI_ClientHandle client,
	DMUI_ActionHandle action,
	DMUI_ActionBindingInfo* binding) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_SetStatusFn)(
	DMUI_ClientHandle client,
	DMUI_Severity severity,
	const char* message) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_PostNotificationFn)(
	DMUI_ClientHandle client,
	const DMUI_NotificationDescriptor* descriptor) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_ReportDiagnosticFn)(
	DMUI_ClientHandle client,
	const DMUI_DiagnosticDescriptor* diagnostic) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_RequestDialogFn)(
	DMUI_ClientHandle client,
	const DMUI_DialogDescriptor* descriptor,
	DMUI_DialogHandle* dialog) DMUI_NOEXCEPT;
// BUFFER_TOO_SMALL leaves the event pending and reports requiredTextCapacity.
typedef DMUI_Result (DMUI_CALL *DMUI_PollDialogEventFn)(
	DMUI_ClientHandle client,
	DMUI_DialogHandle dialog,
	DMUI_DialogEvent* event,
	char* textBuffer,
	uint32_t textCapacity) DMUI_NOEXCEPT;
// accepted != 0 closes the dialog. A rejection may copy error and keeps the
// text open.
typedef DMUI_Result (DMUI_CALL *DMUI_ResolveDialogSubmissionFn)(
	DMUI_ClientHandle client,
	DMUI_DialogHandle dialog,
	uint64_t submissionId,
	uint32_t accepted,
	const char* error) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_CancelDialogFn)(
	DMUI_ClientHandle client,
	DMUI_DialogHandle dialog) DMUI_NOEXCEPT;
// descriptor is the struct named by kind (see DMUI_ImageKind).
typedef DMUI_Result (DMUI_CALL *DMUI_CreateImageFn)(
	DMUI_ClientHandle client,
	DMUI_ImageKind kind,
	const void* descriptor,
	DMUI_ImageHandle* image) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_UpdateImageFn)(
	DMUI_ClientHandle client,
	DMUI_ImageHandle image,
	const DMUI_ImageDescriptor* descriptor) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_ReleaseImageFn)(
	DMUI_ClientHandle client,
	DMUI_ImageHandle image) DMUI_NOEXCEPT;
// A released or invalidated status stays readable only until the slot is
// reused; older handles then return STALE_HANDLE.
typedef DMUI_Result (DMUI_CALL *DMUI_GetImageInfoFn)(
	DMUI_ClientHandle client,
	DMUI_ImageHandle image,
	DMUI_ImageInfo* info) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_ConfigureOverlayFn)(
	DMUI_ClientHandle client,
	DMUI_PageHandle page,
	const DMUI_ManagedOverlayOptions* options) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_ResetOverlayFn)(
	DMUI_ClientHandle client,
	DMUI_PageHandle page) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_SetOverlayFocusFn)(
	DMUI_ClientHandle client,
	DMUI_PageHandle page,
	uint32_t focused) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_GetOverlayInfoFn)(
	DMUI_ClientHandle client,
	DMUI_PageHandle page,
	DMUI_OverlayInfo* info) DMUI_NOEXCEPT;
// Reads Interface\Translations\<owner>_<language>.txt, then <owner>_en.txt.
// requiredCapacity counts the terminator. Needs no client.
typedef DMUI_Result (DMUI_CALL *DMUI_ResolveTextFn)(
	const char* owner,
	const char* key,
	char* buffer,
	uint32_t capacity,
	uint32_t* requiredCapacity) DMUI_NOEXCEPT;
// The one way to get an icon's code point, for a client that puts an icon in
// its own text or drawing. Pure and thread-safe. A successful zero glyph means
// no match; errors also leave it zero.
typedef DMUI_Result (DMUI_CALL *DMUI_ResolveIconGlyphFn)(
	const DMUI_IconResolutionRequest* request,
	uint32_t* glyph) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_OpenExternalFn)(
	DMUI_ClientHandle client,
	const DMUI_ExternalOpenDescriptor* descriptor,
	uint32_t* nativeError) DMUI_NOEXCEPT;
typedef DMUI_Result (DMUI_CALL *DMUI_AttachSwapChainFn)(
	DMUI_ClientHandle client,
	void* nativeSwapChain) DMUI_NOEXCEPT;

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
	DMUI_AttachSwapChainFn attachSwapChain;
} DMUI_HostAPI;

#if defined(_MSC_VER)
#pragma pack(pop)
#endif

// Request the header minor, then lower same-major minors until a table is
// returned. Read or call only slots introduced at or before the negotiated
// minor. A client that needs a newer minor stops there, and the host tells the
// player which plugin asked for a version it does not have.
DMUI_EXPORT const DMUI_HostAPI* DMUI_CALL DMUI_GetAPI(
	uint32_t requestedAbiVersion) DMUI_NOEXCEPT;
