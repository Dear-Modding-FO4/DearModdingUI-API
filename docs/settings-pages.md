# Settings pages

A settings page usually edits one struct. The mod declares the struct's fields once, and the page draws them. The host then provides search, tooltips, the changed mark, and Reset for each row.

## Declare the fields

```cpp
#include <DearModdingUI/Client.h>

#include <array>
#include <string>

namespace ui = dmui::ui;

enum class Quality
{
	kLow,
	kHigh
};

struct Weather
{
	bool fog = true;
	float fogDistance = 40.0f;
	Quality quality = Quality::kHigh;
	uint32_t tint = 0x336699FF;
	bool advanced = false;
	int samples = 16;
};

const dmui::Fields<Weather> kWeatherFields{
	dmui::Section{ "fog", "Fog" },
	dmui::Bool{ "fog", &Weather::fog, { .label = "Fog", .help = "Draws fog in exterior cells." } },
	dmui::Number{ "fogDistance", &Weather::fogDistance,
		{ .label = "Fog distance", .enabledIf = &Weather::fog },
		{ .min = 0, .max = 100, .format = "%.0f", .unit = "m" } },

	dmui::Section{ "look", "Look" },
	dmui::Choice{ "quality", &Weather::quality, { .label = "Quality" },
		{ { Quality::kLow, "Low" }, { Quality::kHigh, "High" } } },
	dmui::Color{ "tint", &Weather::tint, { .label = "Tint" } },
	dmui::Bool{ "advanced", &Weather::advanced, { .label = "Show advanced settings" } },
	dmui::Number{ "samples", &Weather::samples,
		{ .label = "Samples", .visibleIf = &Weather::advanced, .searchWords = "performance" },
		{ .min = 1, .max = 64, .clamp = true } },
	dmui::Note{ "More samples cost frame time." },
};
```

Each entry takes an id, the member it edits, what the row says, and the options of its control. Field ids are unique within the mod. `Fields.h` and `UI.h` list the options, and C++ needs them in that order. A `.unit` follows the number with no space added.

| Entry | Member type | Control |
|---|---|---|
| `Bool` | `bool` | Checkbox |
| `Number` | Any integer or floating-point type | Slider when both bounds are given, otherwise a typed input |
| `Choice` | Any type with `==` | Dropdown, buttons, or list |
| `Color` | `uint32_t`, `0xRRGGBBAA` | Color inputs with a picker, optional swatches, and alpha with `.alpha = true` |
| `Vector` | `std::array` of 2 to 4 numbers | Equal cells |
| `Key` | `std::string`, such as `"Ctrl+F5"` | Key capture. It only stores the chord, so use an [action](overlays-and-hotkeys.md#add-an-action) for a hotkey. |
| `Text` | `dmui::TextInputValue` | Text input. Read it with `Text()` and set it with `Replace()`. |

`Section` starts a section that holds the fields after it. `Note` is a line of text between rows.

A field's default is the value of that member in a fresh `Weather{}`. The host compares against it to show the changed mark and Reset.

`enabledIf` greys out the row and `visibleIf` leaves it out while the condition is false. Both take a `bool` member or a function of `const Weather&`.

A number's bounds limit the slider. A typed value can go past them unless `.clamp` is set.

## Draw and save

```cpp
dmui::Client g_client{ { .id = "weather", .name = "Weather", .version = { 1, 0 } } };
Weather g_weather;

void ApplyWeather(const Weather& a_weather);
void SaveWeather(const Weather& a_weather);

void DrawWeather()
{
	const auto edit = kWeatherFields.PlaceAll(g_weather);
	if (edit.changed)
		ApplyWeather(g_weather);
	if (edit.completed)
		SaveWeather(g_weather);
	if (ui::Button({ .label = "Reset all" }))
	{
		kWeatherFields.Reset(g_weather);
		ApplyWeather(g_weather);
		SaveWeather(g_weather);
	}
}

void AddWeatherPage()
{
	g_client.AddPage({ .id = "weather", .name = "Weather" }, DrawWeather, kWeatherFields);
}
```

`PlaceAll` draws every field under its section.

Pass the list to `AddPage` too, and keep it alive as long as the client. A page can take several lists. This declares the fields, so search finds them before the page is first opened. Placing a field that no page declared fails with `FIELD_NOT_FOUND` and disables the page. An overlay can place fields that one of the mod's pages declared.

Every edit reports two events:

- `changed` is true on each frame the value changes. Use it for a live preview.
- `completed` is true once, when the edit ends, such as when a slider is released. Use it to save.

A row's Reset sets both. A `Text` field also reports `completed` when it loses focus unchanged.

The host never stores a mod's settings. Load the file into the struct when the plugin loads, and keep the struct's initializers as the defaults.

The page writes the struct on the render thread. When another thread reads it, edit a copy and put it back under the mod's lock, or bind to atomics with `dmui::Bind`:

```cpp
Weather CopyWeather();
void StoreWeather(const Weather& a_weather);

void DrawSharedWeather()
{
	auto weather = CopyWeather();
	if (kWeatherFields.PlaceAll(weather).changed)
		StoreWeather(weather);
}
```

A `Text` field cannot be edited through a copy, because each copy moves the caret to the end. Keep the text in a `std::string` and bind the field to it with `dmui::Bind`.

## Place fields one at a time

`Place` draws one row wherever the page wants it, so a page can mix fields with its own logic:

```cpp
void DrawCompactWeather(bool a_loading)
{
	kWeatherFields.Place(g_weather, &Weather::fog);
	kWeatherFields.Place(g_weather, "quality", {
		.unavailable = a_loading,
		.feedback = { dmui::Severity::kWarning, "High is slow in cities." },
		.style = ui::ChoiceStyle::kButtons });
}
```

`PlaceOptions` changes one placement for one frame. It can replace the label, show a message under the row, disable the row while its value is unavailable, or pick another control style.

`PlaceAll` takes no options. Put a field that needs them in a second list, and place it inside a `ui::Section` that the page writes.

A mod that reads a setting only at startup shows the restart message itself. Keep the value the game started with, and compare:

```cpp
// Set once, after the settings file is loaded.
Quality g_startedQuality{};

void DrawQuality()
{
	dmui::PlaceOptions options;
	if (g_weather.quality != g_startedQuality)
		options.feedback = { dmui::Severity::kWarning, "Restart the game to apply this change." };
	kWeatherFields.Place(g_weather, &Weather::quality, options);
}
```

## Edit values outside a struct

`dmui::Bind` takes the place of a member when the value is behind functions. The last argument is the default:

```cpp
struct Game
{};

float GetTimescale();
void SetTimescale(float a_value);

const dmui::Fields<Game> kGameFields{
	dmui::Number{ "timescale",
		dmui::Bind<Game>(
			[](const Game&) { return GetTimescale(); },
			[](Game&, float a_value) { SetTimescale(a_value); },
			20.0f),
		{ .label = "Timescale" }, { .min = 1, .max = 60 } },
};
```

Set `.noDefault = true` for a value with no known default. The row then shows no changed mark and no Reset.

A `Choice` can take a function instead of a list when its options change while the menu is open. `Fields::Add` appends entries for a list built at run time.

## Write a row by hand

`ui::Field` draws a row's label, and the page draws the controls. The page's own search box finds the row, but the menu's search lists only declared fields.

```cpp
std::string g_preset{ "Default" };

void DrawPresetRow()
{
	if (ui::Field row{ "preset", { .label = "Preset",
			.changed = g_preset != "Default", .onReset = [] { g_preset = "Default"; } } })
	{
		if (ui::Layout line{ "line", { ui::Fill(), ui::Fit(), ui::Fit() } })
		{
			line.Next();
			ui::Text(g_preset);
			line.Next();
			if (ui::Button({ .label = "Load", .icon = "folder-open" }))
				row.Feedback(dmui::Severity::kInfo, "Loading.");
			line.Next();
			ui::Button({ .label = "Export", .enabled = g_preset != "Default" });
		}
	}
}
```

The controls are `Toggle`, `Numeric`, `Vector`, `Choice`, `ColorEdit`, `KeyCapture`, `StringList`, `TextInput`, and `Button`. Each edits its variable in place. Their options are the same structs the declared fields take.

## Arrange a page

The host sizes everything. A page says how cells share a line and never computes a width.

| Cell | Size |
|---|---|
| `ui::Fit()` | As large as its content |
| `ui::Fill(weight)` | A share of the space left over |
| `ui::Units(n)` | `n` body font heights |

Call `Next()` before each cell's content. A layout holds up to 8 cells, and `Next()` past the last one starts a new line.

`ui::kVertical` stacks the cells, and a `Fill` cell then takes the rest of the page's height. A vertical layout has no new line, so an extra `Next()` disables the page.

`ui::Section` groups rows under a header that can collapse. `count` adds a number after the title, and `detail` adds muted text at the right end, such as a date. `ui::Panel` is a boxed region with an optional fixed height and scrolling.

A scope is written `if (ui::Section section{ "id", { ... } }) { ... }`. It ends at the closing brace, so the variable needs a name. Ids are unique among siblings, so wrap a loop's body in `const ui::Id id{ index };`.

`const ui::Disabled disabled{ busy };` greys out the rest of its block while `busy` is true.

## Ask first

`dmui::DialogSession` shows one host dialog. It confirms by default, and asks for text when `maxBytes` is set.

```cpp
dmui::DialogSession g_dialog;

void DrawRename()
{
	if (ui::Button({ .label = "Rename preset" }))
	{
		g_dialog.Open(g_client,
			{ .title = "Rename preset", .acceptLabel = "Rename", .cancelLabel = "Cancel",
				.maxBytes = 64, .initialText = g_preset },
			[](std::string_view a_text) -> std::optional<std::string> {
				if (a_text.empty())
					return "Enter a name.";
				g_preset = a_text;
				return std::nullopt;
			});
	}
	g_dialog.Poll();
}
```

Return an error from the submit function to keep the dialog open with that message, or `std::nullopt` to close it. Call `Poll` every frame while the dialog is open.

`Open` returns `BUSY` while any mod's dialog is open. Closing the menu cancels the dialog.

## Open the menu on a page

`Client::SelectPage` opens the menu on one of the mod's settings pages. `Client::RevealField` also scrolls to a field and highlights it. Both work from any thread. `Client::CloseMenu` closes the menu from one of the mod's own pages, for example to [open an overlay](overlays-and-hotkeys.md#take-the-keyboard-and-mouse) from a button.
