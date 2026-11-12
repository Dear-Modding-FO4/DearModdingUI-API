#include <DearModdingUI/Fields.h>

#include <array>
#include <string>

// A settings page and a tool page written the way Fields.h is meant to be
// used, so a change that breaks an author's code breaks here first.
// Tests/runtime checks what they do.
namespace
{
	namespace ui = dmui::ui;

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
		uint32_t tint = 0xFFFFFFFF;
		std::array<float, 3> wind{};
		std::string toggleKey = "F6";
		bool computePath = false;
		dmui::TextInputValue presetName{ "Default" };
	};
	Weather g_weather;
	float g_timescale{ 20.0f };
	std::string g_saved;

	const dmui::Fields<Weather> kWeatherFields{
		dmui::Section{ "fog", "Fog" },
		dmui::Bool{ "fog", &Weather::fog, { .label = "Volumetric fog", .help = "Draws fog that light passes through." } },
		dmui::Number{ "fogDistance", &Weather::fogDistance,
			{ .label = "Fog distance", .min = 0, .max = 100, .format = "%.0f", .unit = "m", .enabledIf = &Weather::fog } },

		dmui::Section{ .id = "quality", .title = "Quality", .collapsible = true },
		dmui::Note{ "Higher settings cost frame time in fog-heavy weather." },
		dmui::Number{ "samples", &Weather::samples, { .label = "Sample count", .min = 1, .max = 32, .acceptedMax = 64 } },
		dmui::Choice{ "quality", &Weather::quality, { .label = "Quality",
			.options = { { Quality::kLow, "Low" }, { Quality::kMedium, "Medium" }, { Quality::kHigh, "High" } } } },
		dmui::Color{ "tint", &Weather::tint, { .label = "Fog tint",
			.presets = { { "White", 0xFFFFFFFF }, { "Dusk", 0xCC8844FF } } } },
		dmui::Vector{ "wind", &Weather::wind, { .label = "Wind", .min = -1, .max = 1 } },
		dmui::Key{ "toggleKey", &Weather::toggleKey, { .label = "Toggle key", .allowClear = true } },
		dmui::Bool{ "compute", &Weather::computePath, { .label = "Use compute path", .restartRequired = true,
			.visibleIf = [](const Weather& a_weather) { return a_weather.quality == Quality::kHigh; },
			.searchWords = "gpu shader" } },

		dmui::Section{ "game", "Game" },
		dmui::Text{ "presetName", &Weather::presetName, { .label = "Preset name", .hint = "Name" } },
		// A value that lives outside the struct.
		dmui::Number{ "timescale",
			dmui::Bind<Weather>([](const Weather&) { return g_timescale; }, [](Weather&, float a_value) { g_timescale = a_value; }, 20.0f),
			{ .label = "Timescale", .min = 1, .max = 60 } },
		dmui::Key{ "screenshotKey",
			dmui::Bind<Weather, std::string>([](const Weather&) { return std::string{ "F12" }; }, [](Weather&, const std::string&) {}, "F12"),
			{ .label = "Screenshot key" } },
	};

	[[maybe_unused]] void DrawWeather()
	{
		ui::Text("Changes apply at once.", { .tone = ui::Tone::kMuted });
		if (kWeatherFields.PlaceAll(g_weather).completed)
			g_saved = kWeatherFields.Snapshot(g_weather);
		if (ui::Button({ .label = "Reset all", .icon = "arrow-counter-clockwise" }))
			kWeatherFields.Reset(g_weather);
		if (ui::Button({ .label = "Undo" }))
			kWeatherFields.Restore(g_weather, g_saved);
	}

	// Declared fields placed one by one, where the page wants them.
	[[maybe_unused]] void DrawTools()
	{
		if (ui::Section section{ "presets", { .title = "Preset" } })
			kWeatherFields.Place(g_weather, &Weather::quality, { .style = ui::ChoiceStyle::kButtons });

		if (ui::Layout line{ "toggles", { ui::Fill(), ui::Fill() } })
		{
			line.Next();
			kWeatherFields.Place(g_weather, &Weather::fog);
			line.Next();
			kWeatherFields.Place(g_weather, &Weather::computePath, { .label = "Compute" });
		}
		kWeatherFields.Place(g_weather, &Weather::fogDistance, { .feedback = g_weather.fogDistance > 80 ?
			dmui::FieldFeedback{ dmui::Severity::kWarning, "Long distances cost several milliseconds." } :
			dmui::FieldFeedback{} });
		kWeatherFields.Place(g_weather, &Weather::samples, { .unavailable = !g_weather.fog, .style = ui::NumericStyle::kInput });
		kWeatherFields.Place(g_weather, "timescale", { .style = ui::NumericStyle::kDrag });
	}
}
