#include <DearModdingUI/Client.h>
#include <DearModdingUI/Draw.h>
#include <DearModdingUI/Fields.h>
#include <DearModdingUI/TextInput.h>
#include <DearModdingUI/TextView.h>
#include <DearModdingUI/UI.h>

#include <array>
#include <string>
#include <vector>

// Pages written the way the kit is meant to be used, so a change that breaks
// an author's code breaks here first.
namespace
{
	namespace ui = dmui::ui;

	enum class DebugMode
	{
		kOff,
		kNormals,
		kDepth
	};

	struct Pass
	{
		std::string name;
		float milliseconds{};
		float share{};
	};

	DebugMode g_debugMode{ DebugMode::kOff };
	std::vector<Pass> g_passes;
	std::array<float, 60> g_samples{};
	bool g_enabled{ true };
	float g_radius{ 200.0f };
	int g_slices{ 4 };
	uint32_t g_tint{ 0xFFFFFFFF };
	std::array<float, 3> g_direction{};
	std::string g_chord{ "Ctrl+F5" };
	std::vector<std::string> g_names;
	bool g_popupOpen{};

	constexpr std::array kDebugModes{
		ui::ChoiceOption<DebugMode>{ DebugMode::kOff, "Off" },
		ui::ChoiceOption<DebugMode>{ DebugMode::kNormals, "Normals", "Shows the surface normals." },
		ui::ChoiceOption<DebugMode>{ .value = DebugMode::kDepth, .label = "Depth", .enabled = false }
	};

	[[maybe_unused]] void DrawTools()
	{
		if (ui::Section section{ "quality", { .title = "Quality", .count = 2u, .collapsible = true } })
		{
			if (ui::Field field{ "debug", { .label = "Debug view",
					.changed = g_debugMode != DebugMode::kOff, .onReset = [] { g_debugMode = DebugMode::kOff; } } })
			{
				if (ui::Layout line{ "debug", { ui::Fill(), ui::Fit() } })
				{
					line.Next();
					if (ui::Choice("mode", g_debugMode, kDebugModes, { .style = ui::ChoiceStyle::kButtons }))
						field.Feedback(dmui::Severity::kInfo, "Applies to the next frame.");
					line.Next();
					if (ui::Button({ .label = "Capture", .icon = "camera" }))
						ui::SetClipboardText("captured");
				}
			}

			if (ui::Field field{ "values", { .label = "Values" } })
			{
				ui::Toggle("enabled", g_enabled, { .label = "Enabled" });
				const ui::Disabled disabled{ !g_enabled };
				if (ui::Numeric("radius", g_radius, { .min = 0, .max = 400, .format = "%.0f", .unit = "cm" }).completed)
					g_slices = 4;
				ui::Numeric("slices", g_slices, { .min = 1, .max = 16, .step = 1, .clamp = true });
				ui::ColorEdit("tint", g_tint, { .alpha = true });
				ui::Vector("direction", g_direction, { .min = -1, .max = 1 });
				ui::KeyCapture("chord", g_chord, { .allowClear = true });
				ui::StringList("names", g_names, { .addHint = "Add a name" });
			}
		}

		if (ui::Panel panel{ "notes", { .heightUnits = 6, .scrollable = true } })
		{
			const ui::Font heading{ dmui::FontRole::kHeading };
			ui::Text("Notes", { .tone = ui::Tone::kAccent });
			for (const auto& name : g_names)
			{
				const ui::Id id{ name };
				if (ui::Selectable(name))
					g_popupOpen = true;
			}
			const std::string text{ "Error: not found" };
			const std::array spans{ ui::MakeSpan(0, 6, { .tone = ui::Tone::kError, .bold = true }) };
			ui::Text(text, { .wrap = true, .spans = spans });
			ui::Text("New", { .tone = ui::Tone::kSuccess, .badge = true });
		}
		if (ui::Popup popup{ "details", g_popupOpen })
		{
			ui::Text("Details");
			if (ui::Shortcut("Escape"))
				g_popupOpen = false;
		}

		ui::Spinner("busy");
		ui::ProgressBar(0.5f, { .overlayText = "Half", .tone = ui::Tone::kWarning });
		ui::Plot("frames", g_samples, { .scaleMax = 33.3f, .heightUnits = 5 });
		ui::Separator();
		ui::Spacing();
		ui::Image(dmui::ImageHandle{});
		const std::array links{ ui::Link{ .label = "Website", .open = { .target = "https://example.com" }, .icon = "globe" } };
		ui::LinkRow("links", links);
		const std::array entries{ ui::FaqEntry{ "restart", "Why restart?", "Some values are read once." } };
		ui::Faq("faq", entries);
		if (ui::IsHovered())
			ui::SetDefaultFocus();
		if (ui::Time().deltaSeconds > ui::Metrics().unit || ui::Pointer().wheel.y > ui::MeasureText("x").x)
			g_enabled = ui::LastResult() == DMUI_RESULT_OK;
	}

	// The cells of a layout and the columns of a table can be built at run time.
	[[maybe_unused]] void DrawBuiltAtRunTime()
	{
		std::vector<DMUI_LayoutCell> cells(g_names.size(), ui::Fill());
		if (ui::Layout line{ "names", cells })
		{
			for (const auto& name : g_names)
			{
				line.Next();
				ui::Text(name);
			}
		}
		std::vector<ui::Column> columns;
		for (const auto& name : g_names)
			columns.push_back({ .label = name });
		if (ui::Table table{ "names", { .noHeader = true, .columns = columns } })
			table.Next();
	}

	[[maybe_unused]] void DrawProfiler()
	{
		if (ui::Layout page{ "page", ui::kVertical, { ui::Fill(), ui::Fit() } })
		{
			page.Next();
			if (ui::Table table{ "passes", { .rowCount = g_passes.size(), .sortable = true,
					.columns = {
						{ .label = "Pass" },
						{ .label = "GPU ms", .cell = ui::Units(6), .defaultSort = true, .descending = true },
						{ .label = "Share", .cell = ui::Units(8) } } } })
			{
				if (table.SortColumn() == 1u && table.SortDescending())
					g_passes.clear();
				for (const auto index : table.Rows())
				{
					const auto& pass = g_passes[index];
					const ui::Id id{ index };
					table.Next();
					ui::Text(pass.name);
					table.Next({ .background = 0x80000040u });
					ui::Text("0.00");
					table.Next();
					ui::ProgressBar(pass.share);
				}
			}
			page.Next();
			ui::Text("summary", { .tone = ui::Tone::kMuted });
		}
	}

	[[maybe_unused]] void DrawGraph()
	{
		const auto canvas = ui::Canvas("frametimes", { .heightUnits = 8 });
		const auto theme = ui::Theme();

		ui::Draw([&](ui::Shapes& a_shapes) {
			a_shapes.RectFilled(canvas.min, canvas.max, theme.rowAlt, 4);
			a_shapes.PushClip(canvas.min, canvas.max);
			std::vector<ui::Vec2> points;
			for (size_t i = 0; i < g_samples.size(); ++i)
				points.push_back(canvas.At(static_cast<float>(i) / static_cast<float>(g_samples.size() - 1), 1.0f - g_samples[i] / 33.3f));
			a_shapes.Polyline(points, theme.accent, 2);
			a_shapes.Text(canvas.min, theme.text, "ms");
			a_shapes.PopClip();
		});

		if (canvas.hovered)
		{
			const auto index = static_cast<size_t>(canvas.FractionX(canvas.pointer.x) * static_cast<float>(g_samples.size() - 1));
			if (ui::Tooltip tooltip{})
				ui::Text(std::to_string(g_samples[index]));
		}
		ui::Draw([&](ui::Shapes& a_shapes) { a_shapes.Circle(canvas.pointer, 4, theme.warning); }, ui::DrawTarget::kForeground);
	}

	enum class Quality
	{
		kLow,
		kMedium,
		kHigh
	};

	struct Weather
	{
		bool fog = true;
		float fogDistance = 40.0f;
		int samples = 16;
		Quality quality = Quality::kMedium;
		uint32_t tint = 0x336699FF;
		std::array<float, 3> wind{ 1.0f, 0.0f, 0.0f };
		std::string key = "Ctrl+F5";
		dmui::TextInputValue name{ "Dusk" };
		bool advanced = false;
		int hidden = 3;
	};

	const dmui::Fields<Weather> kWeatherFields{
		dmui::Section{ "fog", "Fog" },
		dmui::Bool{ "fog", &Weather::fog, { .label = "Fog", .help = "Draws fog.", .restartRequired = true } },
		dmui::Number{ "fogDistance", &Weather::fogDistance, { .label = "Distance", .enabledIf = &Weather::fog },
			{ .min = 0, .max = 100, .format = "%.0f", .unit = "m" } },
		dmui::Note{ "Costs frame time." },
		dmui::Number{ "samples", &Weather::samples, { .label = "Samples", .searchWords = "quality" } },
		dmui::Section{ "look", "Look" },
		dmui::Choice{ "quality", &Weather::quality, { .label = "Quality" },
			{ { Quality::kLow, "Low" }, { Quality::kMedium, "Medium" }, { Quality::kHigh, "High" } } },
		dmui::Color{ "tint", &Weather::tint, { .label = "Tint" }, { .presets = { { "White", 0xFFFFFFFF } } } },
		dmui::Vector{ "wind", &Weather::wind, { .label = "Wind" }, { .min = -1, .max = 1 } },
		dmui::Key{ "key", &Weather::key, { .label = "Key" }, { .allowClear = true } },
		dmui::Text{ "name", &Weather::name, { .label = "Name" }, { .hint = "Preset name" } },
		dmui::Number{ "hidden", &Weather::hidden,
			{ .label = "Hidden", .visibleIf = [](const Weather& a_weather) { return a_weather.advanced; } } },
	};
	Weather g_weather;

	[[maybe_unused]] void DrawWeather()
	{
		if (kWeatherFields.PlaceAll(g_weather).completed)
			kWeatherFields.Reset(g_weather);
		kWeatherFields.Place(g_weather, &Weather::quality, { .label = "Q", .noLabel = true,
			.feedback = { dmui::Severity::kWarning, "Slow" }, .style = ui::ChoiceStyle::kButtons });
		kWeatherFields.Place(g_weather, "fogDistance", { .unavailable = !g_weather.fog, .style = ui::NumericStyle::kDrag });
	}

	// What the MCM bridge does: no struct members, values behind functions, a
	// list built at run time, and a menu whose options change while it is open.
	struct Game
	{};
	float g_timescale{ 20.0f };
	std::string g_mode{ "b" };
	std::string g_title{ "First" };
	std::vector<ui::ChoiceOption<std::string>> g_modes;

	[[maybe_unused]] void DrawBoundFields()
	{
		dmui::Fields<Game> fields;
		fields.Add(dmui::Section{ "game", "Game" });
		fields.Add(dmui::Number{ "timescale",
			dmui::Bind<Game>([](const Game&) { return g_timescale; }, [](Game&, float a_value) { g_timescale = a_value; }, 20.0f),
			{ .label = "Timescale" }, { .min = 1, .max = 60 } });
		fields.Add(dmui::Choice{ "mode",
			dmui::Bind<Game, std::string>([](const Game&) { return g_mode; }, [](Game&, const std::string& a_value) { g_mode = a_value; }, "b"),
			{ .label = "Mode" },
			[](const Game&) { return dmui::View<ui::ChoiceOption<std::string>>(g_modes); } });
		fields.Add(dmui::Text{ "title",
			dmui::Bind<Game, std::string>([](const Game&) { return g_title; }, [](Game&, const std::string& a_value) { g_title = a_value; }, "Untitled"),
			{ .label = "Title" } });
		Game game;
		if (fields.Place(game, "timescale").changed)
			fields.Reset(game);
	}

	dmui::TextInputValue g_command;
	dmui::TextLog g_log{ 1000 };
	ui::TextViewState g_logState;
	std::vector<ui::TextSpan> g_commandSpans;
	std::vector<size_t> g_matches;

	[[maybe_unused]] void DrawConsole()
	{
		ui::TextView("output", g_log, g_logState,
			{ .heightUnits = 12, .followTail = true, .selectable = true, .matches = g_matches, .matchLength = 4, .matchRevision = 1 });
		if (const auto span = g_logState.ClickedSpan())
			g_command.Replace(std::to_string(*span));
		if (!g_logState.AtBottom() && !g_logState.ActiveMatch())
			g_logState.Scroll(ui::TextViewScroll::kBottom);

		const auto edit = ui::TextInput("command", g_command, { .hint = "Command", .style = ui::TextInputStyle::kPlain,
			.historyKeys = true, .completionKey = true, .keepFocusOnSubmit = true,
			.styler = [](std::string_view a_text) -> std::span<const ui::TextSpan> {
				g_commandSpans.assign(1, ui::MakeSpan(0, a_text.size(), { .tone = ui::Tone::kAccent }));
				return g_commandSpans;
			} });
		if (edit.submitted)
		{
			const std::array spans{ ui::MakeSpan(0, 1, { .tone = ui::Tone::kMuted, .interactiveId = 7 }) };
			g_log.Add("> " + g_command.Take(), spans);
			g_log.Add("Unknown command.", ui::Tone::kError);
		}
		else if (edit.historyPrevious || edit.completion)
			g_command.Replace("help", 4);
	}
}
