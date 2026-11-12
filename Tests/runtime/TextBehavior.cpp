#include "Harness.h"

#include <DearModdingUI/TextInput.h>
#include <DearModdingUI/TextView.h>

#include <array>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

// What the text wrappers decide on their own: how an input's string is lent to
// the host and taken back, when replaced text is reloaded, and how a log keeps
// its lines, spans, and line numbers in step.
namespace
{
	namespace ui = dmui::ui;
	using namespace kit_tests;

	struct Host
	{
		// What the host types over the input's text, when not empty.
		std::string typed;
		DMUI_TextInputEvents events{};
		DMUI_Result inputResult{ DMUI_RESULT_OK };
		// What the last textInput call carried.
		std::string seenText;
		size_t seenCapacity{};
		DMUI_TextInputFlags seenFlags{};
		size_t seenCursor{};
		uint32_t styledSpans{};
		DMUI_Result styleResult{ DMUI_RESULT_OK };
		// What the last textView call carried.
		DMUI_TextViewDescriptor view{};
	};

	Host* g_host{};

	DMUI_Result DMUI_CALL TextInput(DMUI_ClientHandle, const char*, DMUI_TextBuffer* a_buffer,
		const DMUI_TextInputOptions* a_options, DMUI_TextInputState* a_state) noexcept
	{
		g_host->seenText = a_buffer->data;
		g_host->seenCapacity = a_buffer->capacity;
		g_host->seenFlags = a_options->flags;
		g_host->seenCursor = a_options->cursor;
		if (g_host->inputResult != DMUI_RESULT_OK)
			return g_host->inputResult;
		if (!g_host->typed.empty())
		{
			const auto needed = g_host->typed.size() + 1;
			if (needed > a_buffer->capacity &&
				a_buffer->resize(a_buffer->userData, needed, &a_buffer->data, &a_buffer->capacity) != DMUI_RESULT_OK)
				return DMUI_RESULT_RESOURCE_EXHAUSTED;
			std::memcpy(a_buffer->data, g_host->typed.c_str(), needed);
		}
		if (a_options->styleSpans)
		{
			const DMUI_TextSpan* spans{};
			g_host->styleResult = a_options->styleSpans(a_options->styleUserData, a_buffer->data, std::strlen(a_buffer->data), &spans, &g_host->styledSpans);
			if (g_host->styleResult != DMUI_RESULT_OK)
				return g_host->styleResult;
		}
		a_state->events = g_host->events;
		a_state->active = 1;
		a_state->cursor = std::strlen(a_buffer->data);
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL TextView(DMUI_ClientHandle, const DMUI_TextViewDescriptor* a_view, DMUI_TextViewState* a_state) noexcept
	{
		g_host->view = *a_view;
		a_state->events = DMUI_TEXT_VIEW_EVENT_SPAN_CLICKED;
		a_state->userId = 77;
		a_state->atBottom = 1;
		return DMUI_RESULT_OK;
	}

	[[nodiscard]] const DMUI_UIAPI& Api()
	{
		static const auto api = [] {
			DMUI_UIAPI table{};
			table.textInput = &TextInput;
			table.textView = &TextView;
			return table;
		}();
		return api;
	}

	template <class Page>
	DMUI_Result Run(Host& a_host, Page&& a_page)
	{
		g_host = &a_host;
		return kit_tests::Run(Api(), a_page);
	}

	void InputLendsItsStringAndTakesItBack()
	{
		Host host;
		dmui::TextInputValue value{ "help" };
		ui::TextEdit edit;

		// Untouched: the host sees the text with room to type, and the value
		// is exactly the text again afterward.
		CHECK(Run(host, [&] { edit = ui::TextInput("command", value); }) == DMUI_RESULT_OK);
		CHECK(host.seenText == "help" && host.seenCapacity > 5);
		CHECK(host.seenFlags == 0);
		CHECK(value.Text() == "help" && !edit.changed);

		// Typing past the capacity grows the same string through the callback.
		host.typed = std::string(300, 'x');
		host.events = DMUI_TEXT_INPUT_EVENT_EDITED | DMUI_TEXT_INPUT_EVENT_SUBMITTED;
		CHECK(Run(host, [&] { edit = ui::TextInput("command", value); }) == DMUI_RESULT_OK);
		CHECK(value.Text() == host.typed);
		CHECK(edit.changed && edit.submitted && edit.completed && !edit.canceled);

		host.typed = "ok";
		host.events = DMUI_TEXT_INPUT_EVENT_FOCUS_LOST;
		CHECK(Run(host, [&] { edit = ui::TextInput("command", value); }) == DMUI_RESULT_OK);
		CHECK(value.Text() == "ok" && !edit.changed && edit.completed && edit.focusLost);
	}

	void ReplacedTextIsReloadedOnce()
	{
		Host host;
		dmui::TextInputValue value{ "old" };
		const auto draw = [&] { ui::TextInput("command", value, { .historyKeys = true }); };

		value.Replace("previous command", 3);
		CHECK(Run(host, draw) == DMUI_RESULT_OK);
		CHECK(host.seenText == "previous command" && host.seenCursor == 3);
		CHECK(host.seenFlags == (DMUI_TEXT_INPUT_HISTORY_KEYS | DMUI_TEXT_INPUT_RELOAD));
		CHECK(Run(host, draw) == DMUI_RESULT_OK);
		CHECK(host.seenFlags == DMUI_TEXT_INPUT_HISTORY_KEYS);

		// A call the host refused did not show the text, so it is asked again.
		value.Replace("retry");
		host.inputResult = DMUI_RESULT_INVALID_ARGUMENT;
		CHECK(Run(host, draw) == DMUI_RESULT_INVALID_ARGUMENT);
		CHECK(value.Text() == "retry");
		host.inputResult = DMUI_RESULT_OK;
		CHECK(Run(host, draw) == DMUI_RESULT_OK);
		CHECK((host.seenFlags & DMUI_TEXT_INPUT_RELOAD) != 0 && host.seenCursor == 5);

		// Taking the text and assigning another value both count as replacing.
		CHECK(value.Take() == "retry" && value.Empty());
		CHECK(Run(host, draw) == DMUI_RESULT_OK);
		CHECK(host.seenText.empty() && (host.seenFlags & DMUI_TEXT_INPUT_RELOAD) != 0);
		value = dmui::TextInputValue{ "assigned" };
		CHECK(Run(host, draw) == DMUI_RESULT_OK);
		CHECK(host.seenText == "assigned" && (host.seenFlags & DMUI_TEXT_INPUT_RELOAD) != 0);
	}

	void StylerSpansReachTheHost()
	{
		Host host;
		dmui::TextInputValue value{ "set timescale 20" };
		std::vector<ui::TextSpan> spans;
		std::string styled;
		CHECK(Run(host, [&] {
			ui::TextInput("command", value, { .styler = [&](std::string_view a_text) -> std::span<const ui::TextSpan> {
				styled = a_text;
				spans.assign(1, ui::MakeSpan(0, 3, { .tone = ui::Tone::kAccent }));
				return spans;
			} });
		}) == DMUI_RESULT_OK);
		CHECK(styled == "set timescale 20" && host.styledSpans == 1);

		// A styler that throws fails the call instead of escaping the host.
		CHECK(Run(host, [&] {
			ui::TextInput("command", value, { .styler = [](std::string_view) -> std::span<const ui::TextSpan> {
				throw std::runtime_error{ "styler" };
			} });
		}) == DMUI_RESULT_CALLBACK_FAILED);
		CHECK(host.styleResult == DMUI_RESULT_CALLBACK_FAILED);
	}

	void LogKeepsLinesSpansAndNumbersInStep()
	{
		dmui::TextLog log{ 4 };
		CHECK(log.LineCount() == 0 && log.LineOffsets().size() == 1);

		log.Add("a");
		const std::array spans{ ui::MakeSpan(0, 2, { .bold = true }) };
		log.Add("bc\nd", spans);
		CHECK(log.Text() == "a\nbc\nd" && log.LineCount() == 3);
		CHECK(log.LineOffsets()[1] == 2 && log.LineOffsets()[2] == 5);
		// The span was given relative to its own text.
		CHECK(log.Spans().size() == 1 && log.Spans()[0].offset == 2);
		const auto revision = log.ContentRevision();
		const auto spanRevision = log.SpanRevision();

		// A fifth line passes the limit of four: the older half goes at once,
		// spans that began in it go too, and the line numbers carry on.
		log.Add("e");
		log.Add("f", ui::Tone::kError);
		CHECK(log.Text() == "e\nf" && log.LineCount() == 2);
		CHECK(log.FirstLineNumber() == 3);
		CHECK(log.Spans().size() == 1 && log.Spans()[0].offset == 2 && log.Spans()[0].length == 1);
		// The host keeps its layout until a revision changes, so a trim that
		// moved every span has to change the span revision.
		CHECK(log.ContentRevision() != revision && log.SpanRevision() != spanRevision);

		const auto beforeClear = log.SpanRevision();
		log.Clear();
		CHECK(log.SpanRevision() != beforeClear);
		CHECK(log.Text().empty() && log.LineCount() == 0 && log.Spans().empty());
		CHECK(log.LineOffsets().size() == 1 && log.FirstLineNumber() == 5);
		log.Add("g");
		CHECK(log.Text() == "g" && log.LineCount() == 1);
	}

	void ViewSendsTheLogAndReportsBack()
	{
		Host host;
		dmui::TextLog log;
		log.Add("one");
		log.Add("two", ui::Tone::kWarning);
		ui::TextViewState state;
		CHECK(!state.ClickedSpan() && !state.ActiveMatch());
		CHECK(Run(host, [&] { ui::TextView("output", log, state, { .followTail = true }); }) == DMUI_RESULT_OK);
		// The line count is the number of starts, and the text has no
		// terminator the host may rely on past its length.
		CHECK(host.view.textLength == 7 && host.view.lineCount == 2 && host.view.lineOffsets[1] == 4);
		CHECK(host.view.spanCount == 1 && host.view.spans[0].offset == 4);
		CHECK(state.ClickedSpan() == 77u && !state.HoveredSpan());

		// An empty log is one empty line, not zero lines.
		dmui::TextLog empty;
		CHECK(Run(host, [&] { ui::TextView("output", empty, state); }) == DMUI_RESULT_OK);
		CHECK(host.view.textLength == 0 && host.view.lineCount == 1 && host.view.lineOffsets[0] == 0);
	}
}

void RunTextBehavior()
{
	InputLendsItsStringAndTakesItBack();
	ReplacedTextIsReloadedOnce();
	StylerSpansReachTheHost();
	LogKeepsLinesSpansAndNumbersInStep();
	ViewSendsTheLogAndReportsBack();
}
