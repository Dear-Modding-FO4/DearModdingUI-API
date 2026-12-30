# Getting started

DearModdingUI (the host) is an F4SE plugin that draws one menu for every mod. A mod adds pages to that menu with this kit. The kit is header-only C++23: a mod links no DLL and does not compile Dear ImGui.

The host owns the look of every row, section, and control, and it owns search, Reset, and controller navigation. The mod owns its values, its page logic, and its settings file.

## Add the kit

Mods built on the [Dear Modding CommonLibF4 fork](https://github.com/Dear-Modding-FO4/commonlibf4) already have it. Include the headers directly.

With xmake, add this repository to the project:

```lua
includes("path/to/dearmoddingui-api")
target("MyPlugin", function()
    add_deps("dearmoddingui-api")
end)
```

With any other build system, add `include/` to the include paths and compile as C++23.

## Add a page

```cpp
#include <DearModdingUI/Client.h>

namespace ui = dmui::ui;

namespace
{
	bool g_enabled = true;

	// One per mod, for the life of the plugin.
	dmui::Client g_client{ { .id = "my_mod", .name = "My Mod", .version = { 1, 0 }, .icon = "sun" } };

	void DrawGeneral()
	{
		if (ui::Field row{ "enabled", { .label = "Enabled" } })
			ui::Toggle("value", g_enabled);
	}
}

// Call from F4SE's kPostPostLoad message.
void InitializeMenu()
{
	if (!g_client.Connect())
		return;
	g_client.AddPage({ .id = "general", .name = "General" }, DrawGeneral);
}
```

`Connect` returns `HOST_NOT_INITIALIZED` when DearModdingUI is not installed, and `UNSUPPORTED_ABI` when it has an older major version than the kit. In both cases no callback runs and the mod keeps working without a menu.

The client id is unique across all mods and names the mod's translation files. Page ids are unique within the mod. Ids use letters, digits, `.`, `_`, and `-`, up to 128 bytes.

`AddCategory` groups pages under a heading in the sidebar. Add a category before the pages that name it. Pages without a category come first. Pages and categories are sorted by `sortKey`, then by name.

[`examples/plugin`](../examples/plugin/PluginExample.cpp) is a complete mod menu. [Settings pages](settings-pages.md) covers pages that edit a settings struct, which is what most mods need.

## Know when calls work

| Call | When it works |
|---|---|
| `Connect`, `AddCategory`, `AddPage`, `AddOverlay`, observers | From `kPostPostLoad` until the game has loaded its data. Every `kGameDataReady` handler runs before that. Later calls return `REGISTRATION_CLOSED`. |
| `AddAction`, `RemoveAction` | Any time after `Connect`, from any thread. |
| Everything in `dmui::ui` | Only inside a page function, which is what `AddPage` and `AddOverlay` are given. |
| Other `Client` calls | Any thread, unless the comment in [`Client.h`](../include/DearModdingUI/Client.h) names a place. |

Page functions, action callbacks, and observers run on the render thread. Action callbacks and observers must not draw.

`ClientInfo::onReady` runs once when the host can draw. `onUnavailable` runs instead when it cannot. Start a fallback menu there, and also when `Connect` fails.

These callbacks run while the game holds its menu lock. Open or close a game menu through the game's UI message queue, because a direct call can deadlock. Queue other changes to the game with F4SE's `TaskInterface`.

The menu also opens at the main menu, before a save is loaded. Check that a game object exists before a page reads it or a button changes it.

Pages, observers, and clients cannot be removed, so a mod must stay loaded until the game exits.

## Handle failures

A `Client` call returns a `Result` that is true on success, or a handle that is empty on failure. `Result::Name()` gives the name for a log.

A `ui::` call returns the useful value and records the first failure. When the page function ends with a failure, the host disables that page for the session and names the failed call on its Health page. An exception thrown by a page function does the same.

A throwing action callback disables that action. Other pages and actions keep working.

`Client::ReportDiagnostic` adds a mod's own problems to the Health page, such as a missing file.

## Use the host's units

| Value | Unit |
|---|---|
| Sizes a mod gives | Units. One unit is the height of the body font, so sizes follow the resolution and the player's UI scale. |
| Positions and sizes the host reports, and drawing | Screen pixels. |
| Times | Seconds. |
| Fractions, such as progress and opacity | 0 to 1. |
| Colors | One `uint32_t`, `0xRRGGBBAA`. |
| Text limits | Bytes, without the terminator. |

`ui::Metrics().unit` is the size of one unit in pixels: 21 at 1080p with the UI scale at 1.

Text is UTF-8. A `dmui::CStr` parameter takes a literal or a `std::string` and never copies it, so the string must outlive the call.

## Translate text

Ship `<client id>_en.txt` and one `<client id>_<language>.txt` per language in `Interface\Translations`. Each line holds a `$key`, a tab, and the text. The files are UTF-8, or UTF-16 LE with a byte order mark.

Pass the key wherever the host shows text, such as `.label = "$MyMod_Enabled"`. The key must be the whole string. The host uses the first translation it finds:

1. The mod's file for the game's language.
2. The mod's English file.
3. The host's own files.

A key found in none of them is shown as the key. Text views, text input contents, and string list items hold data, so the host never translates them. One text span over a whole key styles the whole translation, and other spans on a key are dropped.

For a sentence with a value in it, call `Client::Translate` and format the result. The translator can then put the value anywhere in the sentence.

```cpp
#include <format>

// $MyMod_Loaded	Loaded {} presets
std::string LoadedText(const dmui::Client& a_client, int a_count)
{
	return std::vformat(a_client.Translate("$MyMod_Loaded"), std::make_format_args(a_count));
}
```

`std::vformat` throws when a translation has a broken placeholder, and that disables the page. Call `Translate` from `onReady` on, because it can return the key itself before that. `dmui::ResolveText` needs only the client id, and reports why a lookup failed.

## Pick icons

An icon is a [Phosphor](https://phosphoricons.com) name, such as `"gear"` or `"sun-horizon"`. An empty name lets the host pick one from the title, and `"none"` draws no icon. The host adds one logo that Phosphor lacks, `"nexus-mods-logo"`.

`dmui::ResolveIconGlyph` returns an icon's code point for a mod that puts one in its own text or drawing.

## Keep up with versions

The ABI version is major.minor. A host accepts every mod built for its major at the same or an older minor, so a host update needs no rebuild of the mod.

A mod built with a newer minor still connects to an older host. Calls that host does not have return `UNSUPPORTED_ABI`, and in a page function that result does not disable the page. `Client::AbiMinor()` reports the host's minor.

A mod that moves to a new major needs source changes. The ABI 3 host still runs mods built for ABI 2. [Moving from ABI 2](moving-from-abi-2.md) lists what changed in ABI 3.
