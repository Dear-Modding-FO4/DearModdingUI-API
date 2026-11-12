#include "Harness.h"

#include <DearModdingUI/Draw.h>

#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

// Failure paths a page in the game never takes, and the draw encoding.
namespace
{
	namespace ui = dmui::ui;
	using namespace kit_tests;

	struct Host
	{
		DMUI_Result beginResult{ DMUI_RESULT_OK };
		std::vector<std::vector<uint64_t>> draws;
	};

	Host* g_host{};

	DMUI_Result DMUI_CALL BeginSection(DMUI_ClientHandle, const DMUI_SectionDescriptor* a_section, uint32_t* a_visible) noexcept
	{
		Log(std::string{ "beginSection " } + a_section->id);
		*a_visible = 1;
		return g_host->beginResult;
	}

	DMUI_Result DMUI_CALL BeginLayout(DMUI_ClientHandle, const DMUI_LayoutDescriptor* a_layout, uint32_t* a_visible) noexcept
	{
		Log(std::string{ "beginLayout " } + a_layout->id);
		*a_visible = 1;
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL NextCell(DMUI_ClientHandle, const DMUI_CellOptions*) noexcept
	{
		Log("nextCell");
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL End(DMUI_ClientHandle, DMUI_UIScopeKind a_kind) noexcept
	{
		Log("end " + std::to_string(a_kind));
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL BeginField(DMUI_ClientHandle, const DMUI_FieldDescriptor*, uint32_t* a_visible) noexcept
	{
		*a_visible = 1;
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL EndField(DMUI_ClientHandle, uint32_t* a_reset) noexcept
	{
		*a_reset = 1;
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL Text(DMUI_ClientHandle, const char*, size_t, const DMUI_TextSpan*, uint32_t, const DMUI_TextOptions*) noexcept
	{
		Log("text");
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL Draw(DMUI_ClientHandle, DMUI_DrawTarget, const void* a_commands, size_t a_byteCount) noexcept
	{
		Log("draw " + std::to_string(a_byteCount));
		std::vector<uint64_t> words(a_byteCount / 8);
		std::memcpy(words.data(), a_commands, a_byteCount);
		g_host->draws.push_back(std::move(words));
		return a_byteCount % 8 == 0 && reinterpret_cast<uintptr_t>(a_commands) % 8 == 0 ?
			DMUI_RESULT_OK : DMUI_RESULT_INVALID_ARGUMENT;
	}

	[[nodiscard]] const DMUI_UIAPI& Api()
	{
		static const auto api = [] {
			DMUI_UIAPI table{};
			table.beginSection = &BeginSection;
			table.beginLayout = &BeginLayout;
			table.nextCell = &NextCell;
			table.end = &End;
			table.beginField = &BeginField;
			table.endField = &EndField;
			table.text = &Text;
			table.draw = &Draw;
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

	void ScopesEndOnlyWhatTheHostOpened()
	{
		Host host;
		const auto page = [] {
			if (ui::Section section{ "s" })
				ui::Text("inside");
		};
		// A begin that failed past the thread check still opened a scope.
		host.beginResult = DMUI_RESULT_INVALID_ARGUMENT;
		CHECK(Run(host, page) == DMUI_RESULT_INVALID_ARGUMENT);
		CHECK(Calls() == "beginSection s | end 1");

		// The thread check opens nothing, so nothing is ended.
		host.beginResult = DMUI_RESULT_WRONG_THREAD;
		CHECK(Run(host, page) == DMUI_RESULT_WRONG_THREAD);
		CHECK(Calls() == "beginSection s");

		// Outside a page function the host is never reached.
		g_calls.clear();
		page();
		CHECK(g_calls.empty());

		// Next while an inner container is open never reaches the host.
		host.beginResult = DMUI_RESULT_OK;
		CHECK(Run(host, [] {
			if (ui::Layout line{ "outer", { ui::Fill() } })
			{
				line.Next();
				if (ui::Section section{ "inner" })
					line.Next();
				line.Next();
			}
		}) == DMUI_RESULT_UNBALANCED_SCOPE);
		CHECK(Calls() == "beginLayout outer | nextCell | beginSection inner | end 1 | nextCell | end 3");
	}

	void AThrowingResetHandlerFailsThePage()
	{
		Host host;
		// The handler runs in a destructor, where an escape would terminate.
		CHECK(Run(host, [] {
			if (ui::Field field{ "f", { .label = "F", .onReset = [] { throw std::runtime_error{ "reset" }; } } })
				ui::Text("control");
		}) == DMUI_RESULT_CALLBACK_FAILED);
	}

	void DrawSendsWholeAlignedCommands()
	{
		Host host;
		CHECK(Run(host, [] {
			ui::Draw([](ui::Shapes& a_shapes) {
				a_shapes.Text({ 5, 6 }, 0xFFFFFFFFu, "abc");
				// A draw inside a draw is sent first and leaves the outer alone.
				ui::Draw([](ui::Shapes& a_inner) { a_inner.PopClip(); }, ui::DrawTarget::kForeground);
				a_shapes.PopClip();
			});
			// Nothing to draw sends nothing.
			ui::Draw([](ui::Shapes&) {});
		}) == DMUI_RESULT_OK);
		CHECK(Calls() == "draw 8 | draw 40");
		if (host.draws.size() != 2 || host.draws[1].size() != 5)
			return;

		// The text is padded to the next 8 bytes, where the pop begins.
		const auto* const start = reinterpret_cast<const char*>(host.draws[1].data());
		DMUI_DrawText text{};
		std::memcpy(&text, start, sizeof(text));
		CHECK(text.command.kind == DMUI_DRAW_TEXT && text.command.size == 32 && text.textLength == 3);
		CHECK(std::memcmp(start + sizeof(DMUI_DrawText), "abc", 3) == 0);
		DMUI_DrawCommand pop{};
		std::memcpy(&pop, start + text.command.size, sizeof(pop));
		CHECK(pop.kind == DMUI_DRAW_POP_CLIP && pop.size == 8);
	}
}

void RunUIBehavior()
{
	ScopesEndOnlyWhatTheHostOpened();
	AThrowingResetHandlerFailsThePage();
	DrawSendsWholeAlignedCommands();
}
