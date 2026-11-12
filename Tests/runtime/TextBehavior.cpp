#include "Harness.h"

#include <DearModdingUI/TextInput.h>
#include <DearModdingUI/TextView.h>

#include <array>
#include <cstring>
#include <stdexcept>
#include <string>

// The memory an input lends the host, a styler that throws, and a log's trim.
namespace
{
	namespace ui = dmui::ui;
	using namespace kit_tests;

	// What the host types over the input's text.
	std::string g_typed;

	DMUI_Result DMUI_CALL TextInput(DMUI_ClientHandle, const char*, DMUI_TextBuffer* a_buffer,
		const DMUI_TextInputOptions* a_options, DMUI_TextInputState*) noexcept
	{
		const auto needed = g_typed.size() + 1;
		if (needed > a_buffer->capacity &&
			a_buffer->resize(a_buffer->userData, needed, &a_buffer->data, &a_buffer->capacity) != DMUI_RESULT_OK)
			return DMUI_RESULT_RESOURCE_EXHAUSTED;
		std::memcpy(a_buffer->data, g_typed.c_str(), needed);
		if (!a_options->styleSpans)
			return DMUI_RESULT_OK;
		const DMUI_TextSpan* spans{};
		uint32_t count{};
		return a_options->styleSpans(a_options->styleUserData, a_buffer->data, g_typed.size(), &spans, &count);
	}

	[[nodiscard]] const DMUI_UIAPI& Api()
	{
		static const auto api = [] {
			DMUI_UIAPI table{};
			table.textInput = &TextInput;
			return table;
		}();
		return api;
	}

	void InputTextGrowsAndShrinksWithWhatWasTyped()
	{
		dmui::TextInputValue value{ "help" };
		const auto draw = [&] { ui::TextInput("command", value); };

		// Past the capacity the host grows the same string through its callback.
		g_typed = std::string(300, 'x');
		CHECK(Run(Api(), draw) == DMUI_RESULT_OK);
		CHECK(value.Text() == g_typed);

		// The string ends at the terminator, not at the capacity it was lent.
		g_typed = "ok";
		CHECK(Run(Api(), draw) == DMUI_RESULT_OK);
		CHECK(value.Text() == "ok");
	}

	void AThrowingStylerFailsTheCall()
	{
		dmui::TextInputValue value;
		g_typed = "set timescale 20";
		CHECK(Run(Api(), [&] {
			ui::TextInput("command", value, { .styler = [](std::string_view) -> std::span<const ui::TextSpan> {
				throw std::runtime_error{ "styler" };
			} });
		}) == DMUI_RESULT_CALLBACK_FAILED);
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

		// Passing the limit of four drops the older half and its spans.
		log.Add("e");
		log.Add("f", ui::Tone::kError);
		CHECK(log.Text() == "e\nf" && log.LineCount() == 2);
		CHECK(log.FirstLineNumber() == 3);
		CHECK(log.Spans().size() == 1 && log.Spans()[0].offset == 2 && log.Spans()[0].length == 1);
		// The host keeps its layout until a revision changes.
		CHECK(log.ContentRevision() != revision && log.SpanRevision() != spanRevision);

		const auto beforeClear = log.SpanRevision();
		log.Clear();
		CHECK(log.SpanRevision() != beforeClear);
		CHECK(log.Text().empty() && log.LineCount() == 0 && log.Spans().empty());
		CHECK(log.LineOffsets().size() == 1 && log.FirstLineNumber() == 5);
		log.Add("g");
		CHECK(log.Text() == "g" && log.LineCount() == 1);
	}
}

void RunTextBehavior()
{
	InputTextGrowsAndShrinksWithWhatWasTyped();
	AThrowingStylerFailsTheCall();
	LogKeepsLinesSpansAndNumbersInStep();
}
