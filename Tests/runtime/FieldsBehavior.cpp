#include "Harness.h"

#include <DearModdingUI/Fields.h>

#include <array>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

// What a field list decides on its own: what it places and in what order, how
// each kind's value crosses to the host and back, what it declares, and what
// its text form keeps.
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
		bool advanced = false;
		int hidden = 3;
		int unlisted = 0;
		dmui::TextInputValue name{ "Dusk" };
	};

	// A value that lives outside the struct, as a game setting does.
	float g_timescale{ 20.0f };

	const dmui::Fields<Weather> kFields{
		dmui::Bool{ "fog", &Weather::fog, { .label = "Fog" } },
		dmui::Section{ "fog", "Fog" },
		dmui::Number{ "fogDistance", &Weather::fogDistance,
			{ .label = "Distance", .min = 0, .max = 100, .acceptedMax = 500, .enabledIf = &Weather::fog } },
		dmui::Note{ "Costs frame time." },
		dmui::Number{ "samples", &Weather::samples, { .label = "Samples", .min = 1, .max = 32, .clamp = true } },
		dmui::Section{ "look", "Look" },
		dmui::Choice{ "quality", &Weather::quality, { .label = "Quality",
			.options = { { Quality::kLow, "Low" }, { Quality::kMedium, "Medium" }, { Quality::kHigh, "High" } } } },
		dmui::Color{ "tint", &Weather::tint, { .label = "Tint" } },
		dmui::Vector{ "wind", &Weather::wind, { .label = "Wind" } },
		dmui::Key{ "key", &Weather::key, { .label = "Key" } },
		dmui::Number{ "hidden", &Weather::hidden,
			{ .label = "Hidden", .visibleIf = [](const Weather& a_weather) { return a_weather.advanced; } } },
	};

	struct Host
	{
		uint32_t sectionsVisible{ 1 };
		// What the host does to one field's value.
		std::function<void(std::string_view, void*, DMUI_FieldResult&)> edit;
		// The last field call's options.
		bool reload{};
		std::string label;
		std::string feedback;
		DMUI_FieldOptionFlags flags{};
		DMUI_ChoicePresentation choicePresentation{ 99 };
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
		g_host->label = a_options->label ? a_options->label : "";
		g_host->feedback = a_options->feedback ? a_options->feedback->message : "";
		g_host->flags = a_options->flags;
		if (a_options->descriptor && std::string_view{ a_id } == "quality")
			g_host->choicePresentation = static_cast<const DMUI_ChoiceDescriptor*>(a_options->descriptor)->presentation;
		g_host->reload = a_options->descriptor && std::string_view{ a_id } == "name" &&
			(static_cast<const DMUI_TextInputOptions*>(a_options->descriptor)->flags & DMUI_TEXT_INPUT_RELOAD) != 0;
		if (g_host->edit)
			g_host->edit(a_id, a_value, *a_result);
		return DMUI_RESULT_OK;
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

	void PlaceAllFollowsTheListAndItsConditions()
	{
		Host host;
		Weather weather;
		CHECK(Run(host, [&] { CHECK(!kFields.PlaceAll(weather)); }) == DMUI_RESULT_OK);
		// The hidden field is left out; a value's size is its kind's.
		CHECK(Calls() ==
			"field fog 4 | beginSection fog Fog | field fogDistance 4 | text Costs frame time. | field samples 4 | end 1 | "
			"beginSection look Look | field quality 4 | field tint 4 | field wind 12 | field key 32 | end 1");

		// A false edit condition greys out only that row.
		weather.fog = false;
		weather.advanced = true;
		CHECK(Run(host, [&] { kFields.PlaceAll(weather); }) == DMUI_RESULT_OK);
		CHECK(Calls() ==
			"field fog 4 | beginSection fog Fog | beginDisabled 1 | field fogDistance 4 | end 5 | text Costs frame time. | "
			"field samples 4 | end 1 | "
			"beginSection look Look | field quality 4 | field tint 4 | field wind 12 | field key 32 | field hidden 4 | end 1");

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
		host.edit = [&](std::string_view a_id, void* a_value, DMUI_FieldResult& a_result) {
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
		CHECK(weather.samples == 16);

		// An index the options do not have is not an edit.
		host.edit = [](std::string_view a_id, void* a_value, DMUI_FieldResult& a_result) {
			if (a_id != "quality")
				return;
			*static_cast<int32_t*>(a_value) = 9;
			a_result.changed = a_result.completed = 1;
		};
		CHECK(Run(host, [&] { edit = kFields.PlaceAll(weather); }) == DMUI_RESULT_OK);
		CHECK(!edit.changed && !edit.completed);
		CHECK(weather.quality == Quality::kHigh);
	}

	void PlaceTakesOneMemberAndItsOverrides()
	{
		Host host;
		Weather weather;
		CHECK(Run(host, [&] {
			kFields.Place(weather, &Weather::quality, { .label = "Q", .noLabel = true,
				.feedback = { dmui::Severity::kWarning, "Slow" }, .style = ui::ChoiceStyle::kButtons });
		}) == DMUI_RESULT_OK);
		CHECK(Calls() == "field quality 4");
		CHECK(host.label == "Q");
		CHECK(host.feedback == "Slow");
		CHECK(host.flags == DMUI_FIELD_OPTION_NO_LABEL);
		CHECK(host.choicePresentation == DMUI_CHOICE_PRESENTATION_BUTTONS);

		// A style the kind does not have fails the page and names the field.
		CHECK(Run(host, [&] {
			kFields.Place(weather, &Weather::quality, { .style = ui::NumericStyle::kDrag });
		}) == DMUI_RESULT_INVALID_ARGUMENT);
		CHECK(g_calls.empty());
		CHECK(g_failedId == "quality");

		CHECK(Run(host, [&] { kFields.Place(weather, &Weather::unlisted); }) == DMUI_RESULT_FIELD_NOT_FOUND);
		CHECK(g_calls.empty());
	}

	void SnapshotReadsBackExactly()
	{
		Weather weather;
		weather.fogDistance = 0.1f;
		weather.quality = Quality::kHigh;
		weather.wind = { 0.25f, -1.0f, 3.0f };
		weather.key.clear();
		const auto text = kFields.Snapshot(weather);
		CHECK(text ==
			"fog = true\n"
			"\n[fog]\n"
			"fogDistance = 0.1\n"
			"samples = 16\n"
			"\n[look]\n"
			"quality = 2\n"
			"tint = #336699FF\n"
			"wind = 0.25, -1, 3\n"
			"key = \n"
			"hidden = 3\n");

		Weather restored;
		restored.key = "X";
		kFields.Restore(restored, text);
		CHECK(restored.fogDistance == weather.fogDistance);
		CHECK(restored.quality == Quality::kHigh);
		CHECK(restored.wind == weather.wind);
		CHECK(restored.key.empty());

		// Hand-edited text: limits hold, and what is not a value changes
		// nothing.
		kFields.Restore(restored,
			"; a comment\r\n"
			"  fogDistance=9000\r\n"
			"samples = 99\n"
			"quality = 7\n"
			"tint = #12\n"
			"wind = 1, 2\n"
			"fog = maybe\n"
			"hidden = 4.5\n"
			"unknown = 1\n"
			"no equals sign\n");
		CHECK(restored.fogDistance == 500.0f);
		CHECK(restored.samples == 32);
		CHECK(restored.quality == Quality::kHigh);
		CHECK(restored.tint == 0x336699FF);
		CHECK(restored.wind == weather.wind);
		CHECK(restored.fog);
		CHECK(restored.hidden == 3);

		kFields.Reset(restored);
		CHECK(restored.fogDistance == 40.0f && restored.quality == Quality::kMedium && restored.key == "Ctrl+F5");
	}

	void DeclarationsCarryDefaultsAndSections()
	{
		std::vector<DMUI_FieldDeclaration> declarations;
		kFields.Declare("weather", declarations);
		CHECK(declarations.size() == 8);
		if (declarations.size() != 8)
			return;

		const auto& fog = declarations[0];
		CHECK(fog.structSize == sizeof(DMUI_FieldDeclaration));
		CHECK(fog.kind == DMUI_FIELD_KIND_TOGGLE && std::string_view{ fog.id } == "fog");
		CHECK(std::string_view{ fog.pageId } == "weather" && std::string_view{ fog.label } == "Fog");
		CHECK(fog.sectionCount == 0 && !fog.sections && !fog.help);
		CHECK(static_cast<const DMUI_ToggleDescriptor*>(fog.descriptor)->value == 1);

		const auto& distance = declarations[1];
		CHECK(distance.sectionCount == 1 && std::string_view{ distance.sections->id } == "fog");
		CHECK(std::string_view{ distance.sections->title } == "Fog");
		CHECK(distance.flags == DMUI_FIELD_DECLARATION_HAS_ACCEPTED_MAXIMUM && distance.acceptedMaximum.f == 500.0);
		const auto* const numeric = static_cast<const DMUI_NumericDescriptor*>(distance.descriptor);
		CHECK(numeric->type == DMUI_NUMERIC_TYPE_FLOAT && numeric->value.f == 40.0 && numeric->maximum.f == 100.0);
		CHECK(numeric->presentation == DMUI_NUMERIC_PRESENTATION_SLIDER);
		CHECK(numeric->flags == (DMUI_NUMERIC_HAS_MINIMUM | DMUI_NUMERIC_HAS_MAXIMUM));

		const auto& quality = declarations[3];
		CHECK(quality.kind == DMUI_FIELD_KIND_CHOICE && std::string_view{ quality.sections->id } == "look");
		const auto* const choice = static_cast<const DMUI_ChoiceDescriptor*>(quality.descriptor);
		CHECK(choice->optionCount == 3 && choice->selected == 1);
		CHECK(std::string_view{ choice->options[2].label } == "High" && choice->options[2].enabled == 1);

		CHECK(static_cast<const DMUI_ColorEditDescriptor*>(declarations[4].descriptor)->rgba == 0x336699FF);
		const auto* const vector = static_cast<const DMUI_VectorDescriptor*>(declarations[5].descriptor);
		CHECK(vector->componentCount == 3 && vector->values[0].f == 1.0);
		CHECK(std::string_view{ static_cast<const DMUI_KeyCaptureDescriptor*>(declarations[6].descriptor)->binding } == "Ctrl+F5");
		// A field hidden right now is still declared, so search can find it.
		CHECK(std::string_view{ declarations[7].id } == "hidden");
	}
}

namespace
{
	void BoundAndTextFieldsInAListBuiltAtRunTime()
	{
		dmui::Fields<Weather> fields;
		fields.Add(dmui::Section{ "game", "Game" });
		fields.Add(dmui::Number{ "timescale",
			dmui::Bind<Weather>([](const Weather&) { return g_timescale; }, [](Weather&, float a_value) { g_timescale = a_value; }, 20.0f),
			{ .label = "Timescale", .min = 1, .max = 60 } });
		fields.Add(dmui::Text{ "name", &Weather::name, { .label = "Name", .hint = "Preset name", .maxBytes = 64 } });

		std::vector<DMUI_FieldDeclaration> declarations;
		fields.Declare("game", declarations);
		CHECK(declarations.size() == 2);
		if (declarations.size() != 2)
			return;
		// A bound field's default is the one given to Bind; a text field's is
		// its member's text.
		CHECK(static_cast<const DMUI_NumericDescriptor*>(declarations[0].descriptor)->value.f == 20.0);
		CHECK(std::string_view{ declarations[0].sections->id } == "game");
		CHECK(declarations[1].kind == DMUI_FIELD_KIND_TEXT && std::string_view{ declarations[1].defaultText } == "Dusk");
		CHECK(static_cast<const DMUI_TextInputOptions*>(declarations[1].descriptor)->maxBytes == 64);

		// The host edits a bound value through its getter and setter.
		Host host;
		Weather weather;
		g_timescale = 30.0f;
		float seen{};
		host.edit = [&](std::string_view a_id, void* a_value, DMUI_FieldResult& a_result) {
			if (a_id == "timescale")
			{
				seen = *static_cast<float*>(a_value);
				*static_cast<float*>(a_value) = 45.0f;
				a_result.changed = a_result.completed = 1;
			}
			else if (a_id == "name")
			{
				// Typed into the lent buffer, which has room.
				auto* const buffer = static_cast<DMUI_TextBuffer*>(a_value);
				std::memcpy(buffer->data, "Dawn", 5);
				a_result.changed = 1;
			}
		};
		CHECK(Run(host, [&] { CHECK(fields.Place(weather, "timescale").completed); }) == DMUI_RESULT_OK);
		CHECK(Calls() == "field timescale 4");
		CHECK(seen == 30.0f && g_timescale == 45.0f);
		CHECK(Run(host, [&] { fields.Place(weather, "missing"); }) == DMUI_RESULT_FIELD_NOT_FOUND);

		CHECK(Run(host, [&] { CHECK(fields.Place(weather, &Weather::name).changed); }) == DMUI_RESULT_OK);
		CHECK(weather.name.Text() == "Dawn" && !host.reload);

		// Text keeps its line breaks and edge spaces through the text form,
		// and restored text is shown by the input on its next draw only.
		weather.name.Replace(" two\nlines\\ ");
		const auto text = fields.Snapshot(weather);
		CHECK(text == "[game]\ntimescale = 45\nname = \\stwo\\nlines\\\\\\s\n");
		Weather restored;
		g_timescale = 1.0f;
		host.edit = nullptr;
		fields.Restore(restored, text);
		CHECK(g_timescale == 45.0f && restored.name.Text() == " two\nlines\\ ");
		CHECK(Run(host, [&] { fields.Place(restored, &Weather::name); }) == DMUI_RESULT_OK);
		CHECK(host.reload);
		CHECK(Run(host, [&] { fields.Place(restored, &Weather::name); }) == DMUI_RESULT_OK);
		CHECK(!host.reload);

		fields.Reset(restored);
		CHECK(g_timescale == 20.0f && restored.name.Text() == "Dusk");
	}
}

void RunFieldsBehavior()
{
	BoundAndTextFieldsInAListBuiltAtRunTime();
	PlaceAllFollowsTheListAndItsConditions();
	EditsReachTheMemberOfEachKind();
	PlaceTakesOneMemberAndItsOverrides();
	SnapshotReadsBackExactly();
	DeclarationsCarryDefaultsAndSections();
}
