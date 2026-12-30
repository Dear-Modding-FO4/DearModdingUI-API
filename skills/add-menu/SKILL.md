---
name: add-menu
description: Add a DearModdingUI settings menu to a Fallout 4 F4SE plugin. Use when a mod needs an in-game settings page, an overlay, or a rebindable hotkey through the DearModdingUI (dmui) kit.
---

# Add a DearModdingUI menu

Paths below are inside the kit, the folder that holds `include/DearModdingUI/Client.h`. In a CommonLibF4 project it is usually `lib/commonlibf4/lib/dearmoddingui-api`.

## 1. Look at the mod

Find these before writing code:

- The settings struct or globals, their defaults, and the code that loads and saves them.
- The F4SE message handler, and whether another thread reads the settings.
- Existing user text and translation files.

Check that `DMUI_ABI_MAJOR` in the kit's `API.h` is 3. If the mod already includes `DearModdingUI/Client.h` and was written for ABI 2, use the `move-from-abi-2` skill.

If the kit is missing, follow "Add the kit" in `docs/getting-started.md`.

## 2. Declare the settings

Read `docs/settings-pages.md`. Put the menu in its own source file, such as `src/Menu.cpp`.

- Reuse the mod's settings struct. Its member initializers are the defaults that Reset restores.
- List each setting once in a `dmui::Fields<T>`, grouped by `dmui::Section`. Use `dmui::Bind` for a value behind functions or an atomic.
- Give each field a `label` in words the player knows, and a `help` line when the label is not enough.
- Give a number `min` and `max` only where the mod has real limits. Add `.clamp = true` when a typed value outside them breaks something.
- Use `enabledIf` for a setting that depends on another one.

## 3. Add the page

```cpp
dmui::Client g_client{ { .id = "my_mod", .name = "My Mod", .version = { 1, 0 }, .icon = "sun" } };

void DrawSettings()
{
	const auto edit = kFields.PlaceAll(g_settings);
	if (edit.changed)
		ApplySettings(g_settings);
	if (edit.completed)
		SaveSettings(g_settings);
}

// Call from the F4SE message handler on kPostPostLoad.
void InitializeMenu()
{
	if (!g_client.Connect())
		return;
	g_client.AddPage({ .id = "general", .name = "General" }, DrawSettings, kFields);
}
```

- The client id, field ids, and action ids are stable names. Never build one from a label.
- Pass `kFields` to `AddPage`. Placing a field that no page declared disables the page.
- Save on `completed`. Saving on `changed` writes the file every frame of a drag.
- `Connect` fails when DearModdingUI is not installed. The mod must work without it.
- A page function runs on the render thread. When another thread reads the settings, edit a copy and store it back, as `docs/settings-pages.md` shows.
- Tell the player when a save fails, with `PostNotification`.

## 4. Add the rest only when asked

- Overlays, hotkeys, and notifications are in `docs/overlays-and-hotkeys.md`.
- Tables, plots, images, and logs are in `docs/custom-drawing.md`.
- Translation is in `docs/getting-started.md`. A mod with translation files passes `$Key` as the label.

## 5. Check it

Build the mod with its own build command. Look up a name that does not compile in the headers under `include/DearModdingUI`.

A build does not show that a page draws. Ask the player to open the menu (`End` by default) and look at the page. A page that fails is disabled, and the Health page names the failed call.
