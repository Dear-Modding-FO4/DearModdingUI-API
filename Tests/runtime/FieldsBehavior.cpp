#include "Harness.h"

#include <DearModdingUI/Fields.h>

#include <array>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

// What a field list decides on its own: what it places and in what order, how
// each kind's value crosses to the host and back, and what it declares.
namespace
{
	namespace ui = dmui::ui;
	using namespace kit_tests;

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
		int unlisted = 0;
	};

	const dmui::Fields<Weather> kFields{
		dmui::Bool{ "fog", &Weather::fog, { .label = "Fog" } },
		dmui::Section{ "fog", "Fog" },
		dmui::Number{ "fogDistance", &Weather::fogDistance, { .label = "Distance", .enabledIf = &Weather::fog }, { .min = 0, .max = 100 } },
		dmui::Note{ "Costs frame time." },
		dmui::Number{ "samples", &Weather::samples, { .label = "Samples" } },
		dmui::Section{ "look", "Look" },
		dmui::Choice{ "quality", &Weather::quality, { .label = "Quality" },
			{ { Quality::kLow, "Low" }, { Quality::kMedium, "Medium" }, { Quality::kHigh, "High" } } },
		dmui::Color{ "tint", &Weather::tint, { .label = "Tint" }, { .presets = { { "White", 0xFFFFFFFF } } } },
		dmui::Vector{ "wind", &Weather::wind, { .label = "Wind" } },
		dmui::Key{ "key", &Weather::key, { .label = "Key" } },
		dmui::Text{ "name", &Weather::name, { .label = "Name" }, { .hint = "Preset name" } },
		dmui::Number{ "hidden", &Weather::hidden,
			{ .label = "Hidden", .visibleIf = [](const Weather& a_weather) { return a_weather.advanced; } } },
	};

	struct Host
	{
		uint32_t sectionsVisible{ 1 };
		DMUI_Result result{ DMUI_RESULT_OK };
		// What the host does with one field call.
		std::function<void(std::string_view, void*, const DMUI_FieldOptions&, DMUI_FieldResult&)> onField;
	};

	Host* g_host{};

	DMUI_Result DMUI_CALL BeginSection(DMUI_ClientHandle, const DMUI_SectionDescriptor* a_section, uint32_t* a_visible) noexcept
	{
		Log(std::string{ "beginSection " } + a_section->id + " " + a_section->title);
		*a_visible = g_host->sectionsVisible;
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL BeginDisabled(DMUI_ClientHandle, uint32_t a_disabled) noexcept
	{
		Log("beginDisabled " + std::to_string(a_disabled));
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL End(DMUI_ClientHandle, DMUI_UIScopeKind a_kind) noexcept
	{
		Log("end " + std::to_string(a_kind));
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL Text(DMUI_ClientHandle, const char* a_text, size_t a_length, const DMUI_TextSpan*, uint32_t, const DMUI_TextOptions*) noexcept
	{
		Log("text " + std::string{ a_text, a_length });
		return DMUI_RESULT_OK;
	}

	DMUI_Result DMUI_CALL Field(DMUI_ClientHandle, const char* a_id, void* a_value, uint32_t a_valueSize,
		const DMUI_FieldOptions* a_options, DMUI_FieldResult* a_result) noexcept
	{
		Log(std::string{ "field " } + a_id + " " + std::to_string(a_valueSize));
		if (g_host->result == DMUI_RESULT_OK && g_host->onField)
			g_host->onField(a_id, a_value, *a_options, *a_result);
		return g_host->result;
	}

	[[nodiscard]] const DMUI_UIAPI& Api()
	{
		static const auto api = [] {
			DMUI_UIAPI table{};
			table.beginSection = &BeginSection;
			table.beginDisabled = &BeginDisabled;
			table.end = &End;
			table.text = &Text;
			table.field = &Field;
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

	[[nodiscard]] bool Reloads(const DMUI_FieldOptions& a_options)
	{
		return a_options.descriptor &&
			(static_cast<const DMUI_TextInputOptions*>(a_options.descriptor)->flags & DMUI_TEXT_INPUT_RELOAD) != 0;
	}

	void PlaceAllFollowsTheListAndItsConditions()
	{
		Host host;
		Weather weather;
		CHECK(Run(host, [&] { CHECK(!kFields.PlaceAll(weather)); }) == DMUI_RESULT_OK);
		// The hidden field is left out; a value's size is its kind's.
		CHECK(Calls() ==
			"field fog 4 | beginSection fog Fog | field fogDistance 4 | text Costs frame time. | field samples 4 | end 1 | "
			"beginSection look Look | field quality 4 | field tint 4 | field wind 12 | field key 32 | field name 40 | end 1");

		// A false edit condition greys out only that row.
		weather.fog = false;
		weather.advanced = true;
		CHECK(Run(host, [&] { kFields.PlaceAll(weather); }) == DMUI_RESULT_OK);
		CHECK(Calls() ==
			"field fog 4 | beginSection fog Fog | beginDisabled 1 | field fogDistance 4 | end 5 | text Costs frame time. | "
			"field samples 4 | end 1 | "
			"beginSection look Look | field quality 4 | field tint 4 | field wind 12 | field key 32 | field name 40 | "
			"field hidden 4 | end 1");

		// A closed section's rows are not sent.
		host.sectionsVisible = 0;
		CHECK(Run(host, [&] { kFields.PlaceAll(weather); }) == DMUI_RESULT_OK);
		CHECK(Calls() == "field fog 4 | beginSection fog Fog | end 1 | beginSection look Look | end 1");
	}

	void EditsReachTheMemberOfEachKind()
	{
		Host host;
		Weather weather;
		int32_t qualitySeen{ -2 };
		std::string keySeen;
		host.onField = [&](std::string_view a_id, void* a_value, const DMUI_FieldOptions&, DMUI_FieldResult& a_result) {
			a_result.changed = a_result.completed = 1;
			if (a_id == "fog")
				*static_cast<uint32_t*>(a_value) = 0;
			else if (a_id == "fogDistance")
				*static_cast<float*>(a_value) = 55.0f;
			else if (a_id == "quality")
			{
				qualitySeen = *static_cast<int32_t*>(a_value);
				*static_cast<int32_t*>(a_value) = 2;
			}
			else if (a_id == "tint")
				*static_cast<uint32_t*>(a_value) = 0x11223344;
			else if (a_id == "wind")
				static_cast<float*>(a_value)[2] = 7.0f;
			else if (a_id == "key")
			{
				keySeen = static_cast<const char*>(a_value);
				std::memcpy(a_value, "Alt+K", 6);
			}
			else if (a_id == "name")
				std::memcpy(static_cast<DMUI_TextBuffer*>(a_value)->data, "Dawn", 5);
			else
				a_result.changed = a_result.completed = 0;
		};
		ui::Edit edit;
		CHECK(Run(host, [&] { edit = kFields.PlaceAll(weather); }) == DMUI_RESULT_OK);
		CHECK(edit.changed && edit.completed);
		CHECK(!weather.fog);
		CHECK(weather.fogDistance == 55.0f);
		// The host sees a choice as the option's index and the member gets its
		// value.
		CHECK(qualitySeen == 1);
		CHECK(weather.quality == Quality::kHigh);
		CHECK(weather.tint == 0x11223344);
		CHECK((weather.wind == std::array{ 1.0f, 0.0f, 7.0f }));
		CHECK(keySeen == "Ctrl+F5");
		CHECK(weather.key == "Alt+K");
		CHECK(weather.name.Text() == "Dawn");
		CHECK(weather.samples == 16);

		// An index the options do not have is not an edit.
		host.onField = [](std::string_view a_id, void* a_value, const DMUI_FieldOptions&, DMUI_FieldResult& a_result) {
			if (a_id != "quality")
				return;
			*static_cast<int32_t*>(a_value) = 9;
			a_result.changed = a_result.completed = 1;
		};
		CHECK(Run(host, [&] { edit = kFields.PlaceAll(weather); }) == DMUI_RESULT_OK);
		CHECK(!edit.changed && !edit.completed);
		CHECK(weather.quality == Quality::kHigh);

		kFields.Reset(weather);
		CHECK(weather.fog && weather.quality == Quality::kMedium && weather.key == "Ctrl+F5" && weather.name.Text() == "Dusk");
	}

	void PlaceOverridesOnePlacement()
	{
		Host host;
		Weather weather;
		DMUI_FieldOptions seen{};
		std::string label;
		std::string feedback;
		uint32_t presentation{ 99 };
		host.onField = [&](std::string_view a_id, void*, const DMUI_FieldOptions& a_options, DMUI_FieldResult&) {
			seen = a_options;
			label = a_options.label ? a_options.label : "";
			feedback = a_options.feedback ? a_options.feedback->message : "";
			if (a_options.descriptor && a_id == "quality")
				presentation = static_cast<const DMUI_ChoiceDescriptor*>(a_options.descriptor)->presentation;
			if (a_options.descriptor && a_id == "fogDistance")
				presentation = static_cast<const DMUI_NumericDescriptor*>(a_options.descriptor)->presentation;
		};

		// Nothing given: every declared thing is kept.
		CHECK(Run(host, [&] { kFields.Place(weather, &Weather::quality); }) == DMUI_RESULT_OK);
		CHECK(Calls() == "field quality 4");
		CHECK(!seen.label && !seen.descriptor && !seen.feedback && seen.flags == 0);

		CHECK(Run(host, [&] {
			kFields.Place(weather, &Weather::quality, { .label = "Q", .noLabel = true,
				.feedback = { dmui::Severity::kWarning, "Slow" }, .style = ui::ChoiceStyle::kButtons });
		}) == DMUI_RESULT_OK);
		CHECK(label == "Q" && feedback == "Slow" && seen.flags == DMUI_FIELD_OPTION_NO_LABEL);
		CHECK(presentation == DMUI_CHOICE_PRESENTATION_BUTTONS);

		CHECK(Run(host, [&] { kFields.Place(weather, &Weather::fogDistance, { .style = ui::NumericStyle::kDrag }); }) == DMUI_RESULT_OK);
		CHECK(presentation == DMUI_NUMERIC_PRESENTATION_DRAG);

		// An empty label is "not given": the host would draw "" as a blank.
		const std::string untranslated;
		CHECK(Run(host, [&] { kFields.Place(weather, &Weather::quality, { .label = untranslated }); }) == DMUI_RESULT_OK);
		CHECK(!seen.label);

		// A style the kind does not have fails the page and names the field.
		CHECK(Run(host, [&] {
			kFields.Place(weather, &Weather::quality, { .style = ui::NumericStyle::kDrag });
		}) == DMUI_RESULT_INVALID_ARGUMENT);
		CHECK(g_calls.empty());
		CHECK(g_failedId == "quality");

		CHECK(Run(host, [&] { kFields.Place(weather, &Weather::unlisted); }) == DMUI_RESULT_FIELD_NOT_FOUND);
		CHECK(Run(host, [&] { kFields.Place(weather, "missing"); }) == DMUI_RESULT_FIELD_NOT_FOUND);
		CHECK(g_calls.empty());
	}

	void ReplacedTextInAFieldIsReloadedOnce()
	{
		Host host;
		Weather weather;
		bool reload{};
		std::string shown;
		host.onField = [&](std::string_view, void* a_value, const DMUI_FieldOptions& a_options, DMUI_FieldResult&) {
			reload = Reloads(a_options);
			shown = static_cast<DMUI_TextBuffer*>(a_value)->data;
		};
		const auto draw = [&] { kFields.Place(weather, &Weather::name); };

		CHECK(Run(host, draw) == DMUI_RESULT_OK);
		CHECK(shown == "Dusk" && !reload);

		// A call the host refused did not show the text, so it is asked again.
		weather.name.Replace("Noon");
		host.result = DMUI_RESULT_INVALID_ARGUMENT;
		CHECK(Run(host, draw) == DMUI_RESULT_INVALID_ARGUMENT);
		host.result = DMUI_RESULT_OK;
		CHECK(Run(host, draw) == DMUI_RESULT_OK);
		CHECK(shown == "Noon" && reload);
		CHECK(Run(host, draw) == DMUI_RESULT_OK);
		CHECK(!reload);
	}

	// What the MCM bridge does: no struct members, values behind functions, and
	// a menu whose options change while the page is open.
	struct Game
	{};
	float g_timescale{ 20.0f };
	std::string g_mode{ "b" };
	std::string g_title{ "First" };
	std::vector<ui::ChoiceOption<std::string>> g_modes;

	void BoundValuesInAListBuiltAtRunTime()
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

		Host host;
		Game game;

		// The host edits a bound value through its getter and setter.
		g_timescale = 30.0f;
		float seen{};
		host.onField = [&](std::string_view, void* a_value, const DMUI_FieldOptions&, DMUI_FieldResult& a_result) {
			seen = *static_cast<float*>(a_value);
			*static_cast<float*>(a_value) = 45.0f;
			a_result.changed = a_result.completed = 1;
		};
		CHECK(Run(host, [&] { CHECK(fields.Place(game, "timescale").completed); }) == DMUI_RESULT_OK);
		CHECK(seen == 30.0f && g_timescale == 45.0f);

		// A menu from a function sends that frame's options, with the index of
		// the default among them, and a pick stores that frame's value.
		std::vector<std::string> labels;
		int32_t valueIndex{};
		int32_t defaultIndex{};
		host.onField = [&](std::string_view, void* a_value, const DMUI_FieldOptions& a_options, DMUI_FieldResult& a_result) {
			const auto* const choice = static_cast<const DMUI_ChoiceDescriptor*>(a_options.descriptor);
			labels.clear();
			for (uint32_t i = 0; choice && i < choice->optionCount; ++i)
				labels.emplace_back(choice->options[i].label);
			defaultIndex = choice ? choice->selected : -2;
			valueIndex = *static_cast<int32_t*>(a_value);
			*static_cast<int32_t*>(a_value) = 0;
			a_result.changed = a_result.completed = 1;
		};
		g_modes = { { "a", "Alpha" }, { "b", "Beta" } };
		CHECK(Run(host, [&] { fields.Place(game, "mode"); }) == DMUI_RESULT_OK);
		CHECK((labels == std::vector<std::string>{ "Alpha", "Beta" }) && valueIndex == 1 && defaultIndex == 1);
		CHECK(g_mode == "a");
		g_modes = { { "c", "Gamma" }, { "b", "Beta" }, { "a", "Alpha" } };
		CHECK(Run(host, [&] { fields.Place(game, "mode"); }) == DMUI_RESULT_OK);
		CHECK(labels.size() == 3 && valueIndex == 2 && defaultIndex == 1);
		CHECK(g_mode == "c");

		// A bound string is edited through a buffer that follows the string.
		bool reload{};
		std::string shown;
		std::string typed{ "Second" };
		host.onField = [&](std::string_view, void* a_value, const DMUI_FieldOptions& a_options, DMUI_FieldResult& a_result) {
			auto* const buffer = static_cast<DMUI_TextBuffer*>(a_value);
			reload = Reloads(a_options);
			shown = buffer->data;
			if (typed.empty())
				return;
			std::memcpy(buffer->data, typed.c_str(), typed.size() + 1);
			a_result.changed = 1;
		};
		CHECK(Run(host, [&] { CHECK(fields.Place(game, "title").changed); }) == DMUI_RESULT_OK);
		CHECK(shown == "First" && reload && g_title == "Second");
		typed.clear();
		CHECK(Run(host, [&] { fields.Place(game, "title"); }) == DMUI_RESULT_OK);
		CHECK(shown == "Second" && !reload);
		g_title = "Third";
		CHECK(Run(host, [&] { fields.Place(game, "title"); }) == DMUI_RESULT_OK);
		CHECK(shown == "Third" && reload);

		// A bound field's default is the one given to Bind.
		fields.Reset(game);
		CHECK(g_timescale == 20.0f && g_mode == "b" && g_title == "Untitled");

		std::vector<DMUI_FieldDeclaration> declarations;
		dmui::detail::FieldsAccess::Declare(fields, "game", declarations);
		CHECK(declarations.size() == 3);
		if (declarations.size() != 3)
			return;
		CHECK(static_cast<const DMUI_NumericDescriptor*>(declarations[0].descriptor)->value.f == 20.0);
		// Options that come from a function cannot be declared ahead.
		CHECK(static_cast<const DMUI_ChoiceDescriptor*>(declarations[1].descriptor)->optionCount == 0);
		CHECK(declarations[2].kind == DMUI_FIELD_KIND_TEXT && std::string_view{ declarations[2].defaultText } == "Untitled");
	}

	void DeclarationsCarryDefaultsAndSections()
	{
		std::vector<DMUI_FieldDeclaration> declarations;
		dmui::detail::FieldsAccess::Declare(kFields, "weather", declarations);
		CHECK(declarations.size() == 9);
		if (declarations.size() != 9)
			return;

		// Before any section; the default is the member of a fresh Weather.
		const auto& fog = declarations[0];
		CHECK(fog.kind == DMUI_FIELD_KIND_TOGGLE && std::string_view{ fog.id } == "fog");
		CHECK(std::string_view{ fog.pageId } == "weather" && fog.sectionCount == 0 && !fog.sections);
		CHECK(static_cast<const DMUI_ToggleDescriptor*>(fog.descriptor)->value == 1);

		const auto& distance = declarations[1];
		CHECK(distance.sectionCount == 1 && std::string_view{ distance.sections->id } == "fog");
		const auto* const numeric = static_cast<const DMUI_NumericDescriptor*>(distance.descriptor);
		CHECK(numeric->type == DMUI_NUMERIC_TYPE_FLOAT && numeric->value.f == 40.0 && numeric->maximum.f == 100.0);

		const auto& quality = declarations[3];
		CHECK(std::string_view{ quality.sections->id } == "look");
		const auto* const choice = static_cast<const DMUI_ChoiceDescriptor*>(quality.descriptor);
		CHECK(choice->optionCount == 3 && choice->selected == 1 && std::string_view{ choice->options[2].label } == "High");

		const auto* const color = static_cast<const DMUI_ColorEditDescriptor*>(declarations[4].descriptor);
		CHECK(color->rgba == 0x336699FF && color->presetCount == 1 && std::string_view{ color->presets[0].name } == "White");
		CHECK(static_cast<const DMUI_VectorDescriptor*>(declarations[5].descriptor)->values[0].f == 1.0);
		CHECK(std::string_view{ static_cast<const DMUI_KeyCaptureDescriptor*>(declarations[6].descriptor)->binding } == "Ctrl+F5");
		CHECK(std::string_view{ declarations[7].defaultText } == "Dusk");
		CHECK(std::string_view{ static_cast<const DMUI_TextInputOptions*>(declarations[7].descriptor)->hint } == "Preset name");
		// A field hidden right now is still declared, so search can find it.
		CHECK(std::string_view{ declarations[8].id } == "hidden");
	}
}

void RunFieldsBehavior()
{
	PlaceAllFollowsTheListAndItsConditions();
	EditsReachTheMemberOfEachKind();
	PlaceOverridesOnePlacement();
	ReplacedTextInAFieldIsReloadedOnce();
	BoundValuesInAListBuiltAtRunTime();
	DeclarationsCarryDefaultsAndSections();
}
