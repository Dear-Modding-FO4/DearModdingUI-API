#pragma once

// Generated from schema/ui-contract.json; do not edit.
// Included by DearModdingUI/UI.h after its context implementation.

namespace dmui::detail
{
}

namespace dmui::ui
{
	using Vec2 = DMUI_Vec2;
	using Color32 = uint32_t;
	using ID = uint32_t;

	enum class DrawTarget : uint32_t
	{
		kNone = 0u,
		kWindow = DMUI_DRAW_TARGET_WINDOW,
		kForeground = DMUI_DRAW_TARGET_FOREGROUND,
		kBackground = DMUI_DRAW_TARGET_BACKGROUND
	};

	enum class ScopeKind : uint32_t
	{
		kNone = 0u,
		kSection = DMUI_UI_SCOPE_KIND_SECTION,
		kPanel = DMUI_UI_SCOPE_KIND_PANEL,
		kLayout = DMUI_UI_SCOPE_KIND_LAYOUT,
		kTable = DMUI_UI_SCOPE_KIND_TABLE,
		kDisabled = DMUI_UI_SCOPE_KIND_DISABLED,
		kFont = DMUI_UI_SCOPE_KIND_FONT,
		kID = DMUI_UI_SCOPE_KIND_ID,
		kPopup = DMUI_UI_SCOPE_KIND_POPUP,
		kTooltip = DMUI_UI_SCOPE_KIND_TOOLTIP
	};

	enum class ShortcutFlags : uint32_t
	{
		kNone = 0u,
		kRepeat = DMUI_UI_SHORTCUT_FLAGS_REPEAT
	};

	[[nodiscard]] constexpr ShortcutFlags operator|(
		ShortcutFlags a_left, ShortcutFlags a_right) noexcept
	{
		return static_cast<ShortcutFlags>(
			static_cast<uint32_t>(a_left) |
			static_cast<uint32_t>(a_right));
	}

	[[nodiscard]] constexpr ShortcutFlags operator&(
		ShortcutFlags a_left, ShortcutFlags a_right) noexcept
	{
		return static_cast<ShortcutFlags>(
			static_cast<uint32_t>(a_left) &
			static_cast<uint32_t>(a_right));
	}

	constexpr ShortcutFlags& operator|=(
		ShortcutFlags& a_left, ShortcutFlags a_right) noexcept
	{
		a_left = a_left | a_right;
		return a_left;
	}

	namespace checked
	{
		[[nodiscard]] inline DMUI_Result BeginField(
			const DMUI_FieldDescriptor* field,
		uint32_t* visible) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::beginField>(
				field, visible);
		}

		[[nodiscard]] inline DMUI_Result SetFieldFeedback(
			const DMUI_FieldFeedback* feedback) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::setFieldFeedback>(
				feedback);
		}

		[[nodiscard]] inline DMUI_Result EndField(
			uint32_t* resetPressed) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::endField>(
				resetPressed);
		}

		[[nodiscard]] inline DMUI_Result Field(
			const char* id,
		void* value,
		uint32_t valueSize,
		const DMUI_FieldOptions* options,
		DMUI_FieldResult* result) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::field>(
				id, value, valueSize, options, result);
		}

		[[nodiscard]] inline DMUI_Result BeginSection(
			const DMUI_SectionDescriptor* section,
		uint32_t* visible) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::beginSection>(
				section, visible);
		}

		[[nodiscard]] inline DMUI_Result Toggle(
			const DMUI_ToggleDescriptor* toggle,
		DMUI_ToggleResult* result) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::toggle>(
				toggle, result);
		}

		[[nodiscard]] inline DMUI_Result Numeric(
			const DMUI_NumericDescriptor* numeric,
		DMUI_NumericResult* result) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::numeric>(
				numeric, result);
		}

		[[nodiscard]] inline DMUI_Result Choice(
			const DMUI_ChoiceDescriptor* choice,
		DMUI_ChoiceResult* result) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::choice>(
				choice, result);
		}

		[[nodiscard]] inline DMUI_Result ColorEdit(
			const DMUI_ColorEditDescriptor* color,
		DMUI_ColorEditResult* result) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::colorEdit>(
				color, result);
		}

		[[nodiscard]] inline DMUI_Result KeyCapture(
			const DMUI_KeyCaptureDescriptor* capture,
		DMUI_KeyCaptureResult* result) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::keyCapture>(
				capture, result);
		}

		[[nodiscard]] inline DMUI_Result Vector(
			const DMUI_VectorDescriptor* vector,
		DMUI_VectorResult* result) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::vector>(
				vector, result);
		}

		[[nodiscard]] inline DMUI_Result StringList(
			const DMUI_StringListDescriptor* list,
		DMUI_StringListResult* result) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::stringList>(
				list, result);
		}

		[[nodiscard]] inline DMUI_Result TextInput(
			const char* id,
		DMUI_TextBuffer* buffer,
		const DMUI_TextInputOptions* options,
		DMUI_TextInputState* state) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::textInput>(
				id, buffer, options, state);
		}

		[[nodiscard]] inline DMUI_Result Button(
			const DMUI_ButtonDescriptor* button,
		uint32_t* pressed) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::button>(
				button, pressed);
		}

		[[nodiscard]] inline DMUI_Result Text(
			const char* text,
		size_t textLength,
		const DMUI_TextSpan* spans,
		uint32_t spanCount,
		const DMUI_TextOptions* options) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::text>(
				text, textLength, spans, spanCount, options);
		}

		[[nodiscard]] inline DMUI_Result Selectable(
			const char* label,
		uint32_t selected,
		const DMUI_SelectableOptions* options,
		uint32_t* pressed) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::selectable>(
				label, selected, options, pressed);
		}

		[[nodiscard]] inline DMUI_Result ProgressBar(
			float fraction,
		const DMUI_ProgressBarOptions* options) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::progressBar>(
				fraction, options);
		}

		[[nodiscard]] inline DMUI_Result Spinner(
			const DMUI_SpinnerDescriptor* spinner) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::spinner>(
				spinner);
		}

		[[nodiscard]] inline DMUI_Result Image(
			DMUI_ImageHandle image,
		const DMUI_ImageDrawOptions* options,
		uint32_t* drawn) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::image>(
				image, options, drawn);
		}

		[[nodiscard]] inline DMUI_Result Plot(
			const char* id,
		const DMUI_PlotDescriptor* plot) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::plot>(
				id, plot);
		}

		[[nodiscard]] inline DMUI_Result Separator(
			void) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::separator>(
				);
		}

		[[nodiscard]] inline DMUI_Result Spacing(
			void) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::spacing>(
				);
		}

		[[nodiscard]] inline DMUI_Result TextView(
			const DMUI_TextViewDescriptor* view,
		DMUI_TextViewState* state) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::textView>(
				view, state);
		}

		[[nodiscard]] inline DMUI_Result LinkRow(
			const char* id,
		const DMUI_LinkDescriptor* links,
		uint32_t count) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::linkRow>(
				id, links, count);
		}

		[[nodiscard]] inline DMUI_Result Faq(
			const char* id,
		const DMUI_FaqEntry* entries,
		uint32_t count) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::faq>(
				id, entries, count);
		}

		[[nodiscard]] inline DMUI_Result BeginPanel(
			const DMUI_PanelDescriptor* panel,
		uint32_t* visible) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::beginPanel>(
				panel, visible);
		}

		[[nodiscard]] inline DMUI_Result BeginLayout(
			const DMUI_LayoutDescriptor* layout,
		uint32_t* visible) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::beginLayout>(
				layout, visible);
		}

		[[nodiscard]] inline DMUI_Result BeginTable(
			const DMUI_TableDescriptor* table,
		DMUI_TableResult* result,
		uint32_t* visible) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::beginTable>(
				table, result, visible);
		}

		[[nodiscard]] inline DMUI_Result NextCell(
			const DMUI_CellOptions* options) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::nextCell>(
				options);
		}

		[[nodiscard]] inline DMUI_Result BeginTooltip(
			const DMUI_TooltipOptions* options,
		uint32_t* visible) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::beginTooltip>(
				options, visible);
		}

		[[nodiscard]] inline DMUI_Result BeginPopup(
			const DMUI_PopupDescriptor* popup,
		uint32_t* open,
		uint32_t* visible) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::beginPopup>(
				popup, open, visible);
		}

		[[nodiscard]] inline DMUI_Result BeginDisabled(
			uint32_t disabled) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::beginDisabled>(
				disabled);
		}

		[[nodiscard]] inline DMUI_Result PushID(
			const void* bytes,
		size_t length) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::pushID>(
				bytes, length);
		}

		[[nodiscard]] inline DMUI_Result PushFont(
			DMUI_FontRole role) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::pushFont>(
				role);
		}

		[[nodiscard]] inline DMUI_Result IsHovered(
			const DMUI_HoverOptions* options,
		uint32_t* hovered) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::isHovered>(
				options, hovered);
		}

		[[nodiscard]] inline DMUI_Result SetDefaultFocus(
			void) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::setDefaultFocus>(
				);
		}

		[[nodiscard]] inline DMUI_Result Shortcut(
			const char* chord,
		DMUI_UIShortcutFlags flags,
		uint32_t* pressed) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::shortcut>(
				chord, flags, pressed);
		}

		[[nodiscard]] inline DMUI_Result SetClipboardText(
			const char* text,
		size_t textLength) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::setClipboardText>(
				text, textLength);
		}

		[[nodiscard]] inline DMUI_Result GetStyleMetrics(
			DMUI_StyleMetrics* metrics) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::getStyleMetrics>(
				metrics);
		}

		[[nodiscard]] inline DMUI_Result GetThemeTokens(
			DMUI_ThemeTokens* tokens) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::getThemeTokens>(
				tokens);
		}

		[[nodiscard]] inline DMUI_Result GetPointerState(
			DMUI_PointerState* state) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::getPointerState>(
				state);
		}

		[[nodiscard]] inline DMUI_Result GetTime(
			DMUI_TimeInfo* time) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::getTime>(
				time);
		}

		[[nodiscard]] inline DMUI_Result MeasureText(
			const char* text,
		size_t textLength,
		float wrapWidth,
		DMUI_Vec2* size) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::measureText>(
				text, textLength, wrapWidth, size);
		}

		[[nodiscard]] inline DMUI_Result Canvas(
			const DMUI_CanvasDescriptor* canvas,
		DMUI_CanvasResult* result) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::canvas>(
				canvas, result);
		}

		[[nodiscard]] inline DMUI_Result Draw(
			DMUI_DrawTarget target,
		const void* commands,
		size_t byteCount) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::draw>(
				target, commands, byteCount);
		}

		[[nodiscard]] inline DMUI_Result End(
			DMUI_UIScopeKind kind) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::end>(
				kind);
		}

		[[nodiscard]] inline DMUI_Result AcquireImGui(
			const DMUI_ImGuiRequest* request,
		DMUI_ImGuiAccess* access) noexcept
		{
			return detail::Invoke<&DMUI_UIAPI::acquireImGui>(
				request, access);
		}
	}
}
