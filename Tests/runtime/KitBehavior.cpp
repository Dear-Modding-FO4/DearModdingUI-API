#include <DearModdingUI/Draw.h>
#include <DearModdingUI/UI.h>

#include <array>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

// Runs the kit against a host table that records every call, to check what the
// kit decides on its own: which calls it sends, in what order, and what it
// writes back into the author's variables.
namespace
{
	namespace ui = dmui::ui;

	struct Host
	{
		std::vector<std::string> calls;
		uint32_t visible{ 1 };
		DMUI_Result beginResult{ DMUI_RESULT_OK };
		uint32_t resetPressed{};
		int32_t choiceSeen{ -2 };
		DMUI_ChoiceResult choice{};
		DMUI_StringListResult list{};
		DMUI_TableResult table{};
		std::vector<std::vector<uint64_t>> draws;
		std::vector<DMUI_DrawTarget> drawTargets;
	};

	Host* g_host{};
	int g_failures{};

#define CHECK(condition) \
	do \
	{ \
		if (!(condition)) \
		{ \
			std::printf("FAILED %s:%d: %s\n", __FILE__, __LINE__, #condition); \
			++g_failures; \
		} \
	} while (false)

	void Log(std::string a_call) { g_host->calls.push_back(std::move(a_call)); }

	[[nodiscard]] std::string Calls()
	{
		std::string joined;
		for (const auto& call : g_host->calls)
		{
			if (!joined.empty())
				joined += " | ";
			joined += call;
		}
		return joined;
	}

	DMUI_Result DMUI_CALL BeginSection(DMUI_ClientHandle, const DMUI_SectionDescriptor* a_section, uint32_t* a_visible) noexcept
	{
		Log(std::string{ "beginSection " } + a_section->id);
		*a_visible = g_host->visible;
		return g_host->beginResult;
	}

	DMUI_Result DMUI_CALL BeginLayout(DMUI_ClientHandle, const DMUI_LayoutDescriptor* a_layout, uint32_t* a_visible) noexcept
	{
		Log(std::string{ "beginLayout " } + a_layout->id + " " + std::to_string(a_layout->cellCount));
		*a_visible = 1;
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL BeginTable(DMUI_ClientHandle, const DMUI_TableDescriptor* a_table, DMUI_TableResult* a_result, uint32_t* a_visible) noexcept
	{
		Log(std::string{ "beginTable " } + a_table->id + " " + std::to_string(a_table->columnCount));
		const auto size = a_result->structSize;
		*a_result = g_host->table;
		a_result->structSize = size;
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

	DMUI_Result DMUI_CALL BeginField(DMUI_ClientHandle, const DMUI_FieldDescriptor* a_field, uint32_t* a_visible) noexcept
	{
		Log(std::string{ "beginField " } + a_field->id);
		*a_visible = 1;
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL EndField(DMUI_ClientHandle, uint32_t* a_reset) noexcept
	{
		Log("endField");
		*a_reset = g_host->resetPressed;
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL PushID(DMUI_ClientHandle, const void*, size_t a_length) noexcept
	{
		Log("pushID " + std::to_string(a_length));
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL Text(DMUI_ClientHandle, const char* a_text, size_t a_length, const DMUI_TextSpan*, uint32_t, const DMUI_TextOptions*) noexcept
	{
		Log("text " + std::string{ a_text, a_length });
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL Choice(DMUI_ClientHandle, const DMUI_ChoiceDescriptor* a_choice, DMUI_ChoiceResult* a_result) noexcept
	{
		g_host->choiceSeen = a_choice->selected;
		a_result->selected = g_host->choice.selected;
		a_result->changed = g_host->choice.changed;
		a_result->completed = g_host->choice.completed;
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL StringList(DMUI_ClientHandle, const DMUI_StringListDescriptor*, DMUI_StringListResult* a_result) noexcept
	{
		a_result->event = g_host->list.event;
		a_result->index = g_host->list.index;
		a_result->added = g_host->list.added;
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL Draw(DMUI_ClientHandle, DMUI_DrawTarget a_target, const void* a_commands, size_t a_byteCount) noexcept
	{
		Log("draw " + std::to_string(a_byteCount));
		std::vector<uint64_t> words(a_byteCount / 8);
		std::memcpy(words.data(), a_commands, a_byteCount);
		g_host->draws.push_back(std::move(words));
		g_host->drawTargets.push_back(a_target);
		return a_byteCount % 8 == 0 && reinterpret_cast<uintptr_t>(a_commands) % 8 == 0 ?
			DMUI_RESULT_OK : DMUI_RESULT_INVALID_ARGUMENT;
	}

	[[nodiscard]] const DMUI_UIAPI& Api()
	{
		static const auto api = [] {
			DMUI_UIAPI table{};
			table.beginSection = &BeginSection;
			table.beginLayout = &BeginLayout;
			table.beginTable = &BeginTable;
			table.nextCell = &NextCell;
			table.end = &End;
			table.beginField = &BeginField;
			table.endField = &EndField;
			table.pushID = &PushID;
			table.text = &Text;
			table.choice = &Choice;
			table.stringList = &StringList;
			table.draw = &Draw;
			return table;
		}();
		return api;
	}

	// Runs a page function the way the client's trampoline will.
	template <class Page>
	DMUI_Result Run(Host& a_host, Page&& a_page)
	{
		g_host = &a_host;
		a_host.calls.clear();
		const ui::detail::ScopedContext context{ &Api(), DMUI_ClientHandle{ 1 } };
		try
		{
			a_page();
		}
		catch (...)
		{
			return DMUI_RESULT_CALLBACK_FAILED;
		}
		return context.Result();
	}

	void ScopeBodiesFollowVisibility()
	{
		Host host;
		auto ran = false;
		const auto page = [&] {
			if (ui::Section section{ "s" })
			{
				ran = true;
				ui::Text("inside");
			}
			ui::Text("after");
		};
		CHECK(Run(host, page) == DMUI_RESULT_OK);
		CHECK(ran);
		CHECK(Calls() == "beginSection s | text inside | end 1 | text after");

		// Not visible: the body is skipped and the scope still ends.
		host.visible = 0;
		ran = false;
		CHECK(Run(host, page) == DMUI_RESULT_OK);
		CHECK(!ran);
		CHECK(Calls() == "beginSection s | end 1 | text after");
	}

	void FailedBeginsEndOnlyWhatTheHostOpened()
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
		host.calls.clear();
		page();
		CHECK(host.calls.empty());
	}

	void ScopesEndInnermostFirstEvenWhenThePageThrows()
	{
		Host host;
		CHECK(Run(host, [] {
			if (ui::Section section{ "s" })
			{
				if (ui::Layout line{ "l", { ui::Fill(), ui::Fit() } })
					throw std::runtime_error{ "page" };
			}
		}) == DMUI_RESULT_CALLBACK_FAILED);
		CHECK(Calls() == "beginSection s | beginLayout l 2 | end 3 | end 1");
	}

	void TableRowsTakeAnIdPerRow()
	{
		Host host;
		host.table.firstRow = 2;
		host.table.lastRow = 4;
		host.table.sortColumn = DMUI_TABLE_NO_SORT;
		std::vector<size_t> drawn;
		CHECK(Run(host, [&] {
			if (ui::Table table{ "t", { .rowCount = 10, .columns = { { .label = "A" }, { .label = "B" } } } })
			{
				CHECK(!table.SortColumn());
				for (const auto index : table.Rows())
				{
					const ui::Id id{ index };
					drawn.push_back(index);
					table.Next();
					table.Next();
				}
			}
		}) == DMUI_RESULT_OK);
		CHECK((drawn == std::vector<size_t>{ 2, 3 }));
		CHECK(Calls() ==
			"beginTable t 2 | pushID 8 | nextCell | nextCell | end 7 | pushID 8 | nextCell | nextCell | end 7 | end 4");
	}

	void NextIsRefusedWhileAnInnerContainerIsOpen()
	{
		Host host;
		CHECK(Run(host, [] {
			if (ui::Layout line{ "outer", { ui::Fill() } })
			{
				line.Next();
				if (ui::Section section{ "inner" })
					line.Next();
				line.Next();
			}
		}) == DMUI_RESULT_UNBALANCED_SCOPE);
		// The misplaced call never reaches the host; the two valid ones do.
		CHECK(Calls() == "beginLayout outer 1 | nextCell | beginSection inner | end 1 | nextCell | end 3");
	}

	void FieldResetRunsAfterTheRowEnds()
	{
		Host host;
		host.resetPressed = 1;
		auto value = 5;
		std::string callsAtReset;
		CHECK(Run(host, [&] {
			if (ui::Field field{ "f", { .label = "F", .changed = true, .onReset = [&] {
					callsAtReset = Calls();
					value = 0;
				} } })
				ui::Text("control");
		}) == DMUI_RESULT_OK);
		CHECK(value == 0);
		CHECK(callsAtReset == "beginField f | text control | endField");

		// A reset handler that throws fails the page instead of escaping.
		CHECK(Run(host, [] {
			if (ui::Field field{ "f", { .label = "F", .onReset = [] { throw std::runtime_error{ "reset" }; } } })
				ui::Text("control");
		}) == DMUI_RESULT_CALLBACK_FAILED);
	}

	void ChoicePicksByValue()
	{
		Host host;
		const std::array options{
			ui::ChoiceOption<int>{ 10, "Ten" }, ui::ChoiceOption<int>{ 20, "Twenty" }, ui::ChoiceOption<int>{ 30, "Thirty" }
		};

		auto value = 20;
		host.choice = { .selected = 2, .changed = 1, .completed = 1 };
		ui::Edit edit;
		CHECK(Run(host, [&] { edit = ui::Choice("c", value, options); }) == DMUI_RESULT_OK);
		CHECK(host.choiceSeen == 1);
		CHECK(value == 30);
		CHECK(edit.changed && edit.completed);

		// A value that is not an option is shown as unmatched and left alone.
		value = 99;
		host.choice = { .selected = -1, .changed = 0, .completed = 0 };
		CHECK(Run(host, [&] { edit = ui::Choice("c", value, options); }) == DMUI_RESULT_OK);
		CHECK(host.choiceSeen == -1);
		CHECK(value == 99);
		CHECK(!edit);

		// An index the options do not have is never written back.
		host.choice = { .selected = 7, .changed = 1, .completed = 1 };
		CHECK(Run(host, [&] { edit = ui::Choice("c", value, options); }) == DMUI_RESULT_OK);
		CHECK(value == 99);
		CHECK(!edit);
	}

	void StringListAppliesTheEvent()
	{
		Host host;
		std::vector<std::string> items{ "a", "b" };

		host.list = { .event = DMUI_STRING_LIST_EVENT_ADDED, .added = "c" };
		CHECK(Run(host, [&] { CHECK(ui::StringList("l", items).changed); }) == DMUI_RESULT_OK);
		CHECK((items == std::vector<std::string>{ "a", "b", "c" }));

		host.list = { .event = DMUI_STRING_LIST_EVENT_REMOVED, .index = 0 };
		CHECK(Run(host, [&] { CHECK(ui::StringList("l", items).changed); }) == DMUI_RESULT_OK);
		CHECK((items == std::vector<std::string>{ "b", "c" }));

		// An index past the end removes nothing.
		host.list = { .event = DMUI_STRING_LIST_EVENT_REMOVED, .index = 9 };
		CHECK(Run(host, [&] { CHECK(!ui::StringList("l", items).changed); }) == DMUI_RESULT_OK);
		CHECK(items.size() == 2);
	}

	void DrawSendsWholeAlignedCommands()
	{
		Host host;
		const std::array points{ ui::Vec2{ 0, 0 }, ui::Vec2{ 1, 1 }, ui::Vec2{ 2, 0 } };
		CHECK(Run(host, [&] {
			ui::Draw([&](ui::Shapes& a_shapes) {
				a_shapes.Line({ 1, 2 }, { 3, 4 }, 0xFF0000FFu, 2);
				a_shapes.Text({ 5, 6 }, 0xFFFFFFFFu, "abc");
				a_shapes.Polyline(points, 0x00FF00FFu);
				// A draw inside a draw is its own call, sent first.
				ui::Draw([](ui::Shapes& a_inner) { a_inner.PopClip(); }, ui::DrawTarget::kForeground);
				a_shapes.PopClip();
			});
			// Nothing to draw sends nothing.
			ui::Draw([](ui::Shapes&) {});
		}) == DMUI_RESULT_OK);
		CHECK(Calls() == "draw 8 | draw 120");
		CHECK(host.drawTargets[0] == DMUI_DRAW_TARGET_FOREGROUND);
		CHECK(host.drawTargets[1] == DMUI_DRAW_TARGET_WINDOW);

		// Walk the outer buffer by each command's own size.
		const auto* cursor = reinterpret_cast<const char*>(host.draws[1].data());
		const auto read = [&](auto& a_command) {
			std::memcpy(&a_command, cursor, sizeof(a_command));
			cursor += a_command.command.size;
		};
		DMUI_DrawLine line{};
		read(line);
		CHECK(line.command.kind == DMUI_DRAW_LINE && line.command.size == 32);
		CHECK(line.p2.x == 3 && line.thickness == 2);

		DMUI_DrawText text{};
		const auto* const textStart = cursor;
		read(text);
		CHECK(text.command.kind == DMUI_DRAW_TEXT && text.command.size == 32 && text.textLength == 3);
		CHECK(std::memcmp(textStart + sizeof(DMUI_DrawText), "abc", 3) == 0);

		DMUI_DrawPath path{};
		const auto* const pathStart = cursor;
		read(path);
		CHECK(path.command.kind == DMUI_DRAW_POLYLINE && path.pointCount == 3);
		CHECK(path.command.size == sizeof(DMUI_DrawPath) + 3 * sizeof(DMUI_Vec2));
		ui::Vec2 last{};
		std::memcpy(&last, pathStart + sizeof(DMUI_DrawPath) + 2 * sizeof(DMUI_Vec2), sizeof(last));
		CHECK(last.x == 2);

		DMUI_DrawCommand pop{};
		std::memcpy(&pop, cursor, sizeof(pop));
		CHECK(pop.kind == DMUI_DRAW_POP_CLIP && pop.size == 8);
	}
}

int main()
{
	ScopeBodiesFollowVisibility();
	FailedBeginsEndOnlyWhatTheHostOpened();
	ScopesEndInnermostFirstEvenWhenThePageThrows();
	TableRowsTakeAnIdPerRow();
	NextIsRefusedWhileAnInnerContainerIsOpen();
	FieldResetRunsAfterTheRowEnds();
	ChoicePicksByValue();
	StringListAppliesTheEvent();
	DrawSendsWholeAlignedCommands();
	std::printf(g_failures == 0 ? "kit behavior: all checks passed\n" : "kit behavior: %d checks failed\n", g_failures);
	return g_failures == 0 ? 0 : 1;
}
