#pragma once

#include <DearModdingUI/UI.h>

#include <algorithm>
#include <climits>

// A text input and the value it edits.
//
//   dmui::TextInputValue g_command;
//
//   if (ui::TextInput("command", g_command, { .hint = "Command" }).submitted)
//       Run(g_command.Take());
//
// The host edits the value's text in place, so the value outlives the frame:
// keep it beside the page's other state.

namespace dmui
{
	namespace ui::detail
	{
		class TextBufferLoan;
	}

	// The text one text input edits. To change it from code use Replace, Take,
	// or assign another TextInputValue: each tells the input to show the new
	// text. A std::string cannot be assigned to it.
	class TextInputValue
	{
	public:
		TextInputValue() noexcept = default;
		explicit TextInputValue(std::string_view a_text) :
			m_text(a_text.substr(0, a_text.find('\0'))) {}

		TextInputValue(const TextInputValue&) = default;
		TextInputValue(TextInputValue&&) noexcept = default;
		TextInputValue& operator=(const TextInputValue& a_other)
		{
			if (this != &a_other)
				Replace(a_other.m_text);
			return *this;
		}
		TextInputValue& operator=(TextInputValue&& a_other)
		{
			if (this != &a_other)
				Replace(a_other.m_text);
			return *this;
		}

		[[nodiscard]] const std::string& Text() const noexcept { return m_text; }
		[[nodiscard]] bool Empty() const noexcept { return m_text.empty(); }

		// Sets the text and puts the caret at a_cursor, a byte offset on a
		// UTF-8 boundary; by default the end. Text stops at a NUL.
		void Replace(std::string_view a_text, size_t a_cursor = SIZE_MAX)
		{
			m_text.assign(a_text.substr(0, a_text.find('\0')));
			m_cursor = (std::min)(a_cursor, m_text.size());
			m_reload = true;
		}

		// Returns the text and leaves the input empty.
		[[nodiscard]] std::string Take()
		{
			auto text = std::move(m_text);
			Replace({});
			return text;
		}

	private:
		friend class ui::detail::TextBufferLoan;

		std::string m_text;
		// Where the caret goes when the input next shows replaced text.
		size_t m_cursor{};
		bool m_reload{};
	};
}

namespace dmui::ui
{
	namespace detail
	{
		// Lends a TextInputValue's string to the host for one call: padded to
		// its capacity going in, cut back to the terminator coming out.
		class TextBufferLoan
		{
		public:
			explicit TextBufferLoan(TextInputValue& a_value) :
				m_value(a_value)
			{
				auto& text = m_value.m_text;
				text.resize((std::max)(text.capacity(), text.size() + kSlack));
				m_native.data = text.data();
				m_native.capacity = text.size() + 1;
				m_native.resize = &Resize;
				m_native.userData = this;
			}

			~TextBufferLoan()
			{
				auto& text = m_value.m_text;
				text.resize(strnlen(text.data(), text.size()));
			}

			TextBufferLoan(const TextBufferLoan&) = delete;
			TextBufferLoan& operator=(const TextBufferLoan&) = delete;

			[[nodiscard]] DMUI_TextBuffer* Native() noexcept { return &m_native; }
			// The text was replaced from code since the host last showed it.
			[[nodiscard]] bool Reloading() const noexcept { return m_value.m_reload; }
			// Asks the host to show replaced text and where to put the caret.
			void Prepare(DMUI_TextInputOptions& a_options) const noexcept
			{
				if (!m_value.m_reload)
					return;
				a_options.flags |= DMUI_TEXT_INPUT_RELOAD;
				a_options.cursor = m_value.m_cursor;
			}
			// A call the host refused did not show the text, so it is asked
			// again.
			void Finish(DMUI_Result a_result) noexcept
			{
				if (a_result == DMUI_RESULT_OK)
					m_value.m_reload = false;
			}

		private:
			static constexpr size_t kSlack{ 63 };

			static DMUI_Result DMUI_CALL Resize(void* a_userData, size_t a_minimumCapacity, char** a_data, size_t* a_capacity) noexcept
			{
				constexpr size_t limit{ INT_MAX };
				auto& text = static_cast<TextBufferLoan*>(a_userData)->m_value.m_text;
				if (a_minimumCapacity > limit)
					return DMUI_RESULT_INVALID_ARGUMENT;
				if (a_minimumCapacity > text.size() + 1)
				{
					try
					{
						text.resize((std::min)((std::max)(a_minimumCapacity - 1, text.size() * 2), limit - 1));
					}
					catch (...)
					{
						return DMUI_RESULT_RESOURCE_EXHAUSTED;
					}
				}
				*a_data = text.data();
				*a_capacity = text.size() + 1;
				return DMUI_RESULT_OK;
			}

			TextInputValue& m_value;
			DMUI_TextBuffer m_native{ Sized<DMUI_TextBuffer>() };
		};
	}

	enum class TextInputStyle : uint32_t
	{
		kPlain = DMUI_TEXT_INPUT_STYLE_PLAIN,
		// The host's search frame with a magnifier.
		kSearch = DMUI_TEXT_INPUT_STYLE_SEARCH
	};

	// Colors an input: given the text as it will draw, returns spans that stay
	// valid until the input returns. It must not draw.
	using TextStyler = std::function<std::span<const TextSpan>(std::string_view)>;

	struct TextInputOptions
	{
		// Shown while the input is empty.
		CStr hint;
		TextInputStyle style{ TextInputStyle::kPlain };
		// Limit on the text, in bytes; zero is unlimited.
		uint32_t maxBytes{};
		// More than one makes a multi-line input, which has no hint, history
		// keys, completion key, or styler.
		uint32_t lines{};
		// Up and Down report historyPrevious and historyNext instead of moving.
		bool historyKeys{};
		// Tab reports completion instead of moving focus.
		bool completionKey{};
		// Escape reports canceled instead of reverting and leaving the input.
		bool captureCancel{};
		bool keepFocusOnSubmit{};
		// Focuses the input if it is inactive.
		bool requestFocus{};
		// Draws the text in the monospace role.
		TextStyler styler;
	};

	// What a text input did this frame. changed is set when the text was
	// edited, completed when it was submitted or lost focus.
	struct TextEdit : Edit
	{
		bool submitted{};
		bool historyPrevious{};
		bool historyNext{};
		bool completion{};
		bool canceled{};
		bool focusLost{};
		// Everything below is zero while the input is inactive.
		bool active{};
		// cursor and the selection are byte offsets; equal when nothing is
		// selected.
		size_t cursor{};
		size_t selectionStart{};
		size_t selectionEnd{};
		float lineHeight{};
		// Top-left of the caret's line, in screen pixels.
		Vec2 caretPosition{};
	};

	namespace detail
	{
		inline DMUI_Result DMUI_CALL StyleText(void* a_userData, const char* a_text, size_t a_length,
			const DMUI_TextSpan** a_spans, uint32_t* a_count) noexcept
		{
			try
			{
				const auto spans = (*static_cast<const TextStyler*>(a_userData))(std::string_view{ a_text, a_length });
				*a_spans = spans.data();
				*a_count = static_cast<uint32_t>(spans.size());
				return DMUI_RESULT_OK;
			}
			catch (...)
			{
				return DMUI_RESULT_CALLBACK_FAILED;
			}
		}
	}

	namespace detail
	{
		// Points at a_options' styler, which must outlive the descriptor.
		[[nodiscard]] inline DMUI_TextInputOptions NativeTextInput(const TextInputOptions& a_options) noexcept
		{
			auto native = Sized<DMUI_TextInputOptions>();
			native.style = static_cast<DMUI_TextInputStyle>(a_options.style);
			native.hint = a_options.hint.c_str();
			native.maxBytes = a_options.maxBytes;
			native.lines = a_options.lines;
			native.flags =
				(a_options.historyKeys ? DMUI_TEXT_INPUT_HISTORY_KEYS : 0u) |
				(a_options.completionKey ? DMUI_TEXT_INPUT_COMPLETION_KEY : 0u) |
				(a_options.captureCancel ? DMUI_TEXT_INPUT_CAPTURE_CANCEL : 0u) |
				(a_options.keepFocusOnSubmit ? DMUI_TEXT_INPUT_KEEP_FOCUS_ON_SUBMIT : 0u) |
				(a_options.requestFocus ? DMUI_TEXT_INPUT_REQUEST_FOCUS : 0u);
			if (a_options.styler)
			{
				native.styleSpans = &StyleText;
				native.styleUserData = const_cast<TextStyler*>(&a_options.styler);
			}
			return native;
		}
	}

	inline TextEdit TextInput(CStr a_id, TextInputValue& a_value, const TextInputOptions& a_options = {})
	{
		detail::TextBufferLoan loan{ a_value };
		auto native = detail::NativeTextInput(a_options);
		loan.Prepare(native);
		auto state = detail::Sized<DMUI_TextInputState>();
		const auto result = checked::TextInput(a_id.c_str(), loan.Native(), &native, &state);
		detail::Record(result, "textInput");
		loan.Finish(result);

		const auto has = [&](DMUI_TextInputEvents a_event) { return (state.events & a_event) != 0; };
		TextEdit edit;
		edit.changed = has(DMUI_TEXT_INPUT_EVENT_EDITED);
		edit.submitted = has(DMUI_TEXT_INPUT_EVENT_SUBMITTED);
		edit.historyPrevious = has(DMUI_TEXT_INPUT_EVENT_HISTORY_PREVIOUS);
		edit.historyNext = has(DMUI_TEXT_INPUT_EVENT_HISTORY_NEXT);
		edit.completion = has(DMUI_TEXT_INPUT_EVENT_COMPLETION);
		edit.canceled = has(DMUI_TEXT_INPUT_EVENT_CANCELED);
		edit.focusLost = has(DMUI_TEXT_INPUT_EVENT_FOCUS_LOST);
		edit.completed = edit.submitted || edit.focusLost;
		edit.active = state.active != 0;
		edit.cursor = state.cursor;
		edit.selectionStart = state.selectionStart;
		edit.selectionEnd = state.selectionEnd;
		edit.lineHeight = state.lineHeight;
		edit.caretPosition = state.caretPosition;
		return edit;
	}
}
