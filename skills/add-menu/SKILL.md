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

Check that `DMUI_ABI_MAJOR` in the kit's `API.h` is 3. If it is 2, update CommonLibF4 or the kit. If the mod already has a DearModdingUI menu written for ABI 2, use the `move-from-abi-2` skill.

If the kit is missing, add https://github.com/Dear-Modding-FO4/DearModdingUI-API as a submodule. "Add the kit" in its `docs/getting-started.md` shows the build setup.

## 2. Declare the settings

Read `docs/settings-pages.md`. Put the menu in its own source file, such as `src/Menu.cpp`.

- Reuse the mod's settings struct. Its member initializers are the defaults that Reset restores, so first move defaults there if the loader sets them.
- List each setting once in a `dmui::Fields<T>`, grouped by `dmui::Section`. Use `dmui::Bind` for a value behind functions or an atomic.
- Give each field a `label` in words the player knows, and a `help` line when the label is not enough.
- The client id, page ids, field ids, and action ids are stable names. Never build one from a label.
- Give a number `min` and `max` only where the mod has real limits. Add `.clamp = true` when a typed value outside them breaks something.
- Use `enabledIf` for a setting that depends on another one.

## 3. Add the page

Follow "Draw and save" in `docs/settings-pages.md` for the page, and "Add a page" and "Know when calls work" in `docs/getting-started.md` for the connection. Then check these:

- The connection starts from the mod's `kPostPostLoad` handler. The mod still works when `Connect` fails, because DearModdingUI may not be installed.
- `AddPage` gets every `Fields` list that the page places. A field that no page declared disables the page.
- The mod applies on `changed` and saves on `completed`. Saving on `changed` writes the file on every frame of a drag.
- Code that changes the game goes through a function of the mod, defined outside the menu file, that calls `F4SE::GetTaskInterface()->AddTask(...)`. This also holds for code that runs from `changed` or a button. A direct call can deadlock, because the page runs while the game holds its menu lock. The task checks that the game object exists, because the menu also opens at the main menu.
- Settings that another thread reads are edited as a copy and stored back.
- A failed save tells the player with `PostNotification`.

## 4. Add the rest only when asked

- Overlays, hotkeys, and notifications are in `docs/overlays-and-hotkeys.md`.
- Tables, plots, images, and logs are in `docs/custom-drawing.md`.
- Translation is in `docs/getting-started.md`. A mod with translation files passes `$Key` as the label.

## 5. Check it

Build the mod with its own build command. Look up a name that does not compile in the headers under `include/DearModdingUI`.

Then look at each page with the preview, as `docs/preview.md` shows: build the menu as a DLL, take a picture of the page, and open the picture. A page that fails is disabled, and the Health page names the failed call.

The preview has no game. Ask the user to check in Fallout 4 that the settings do what they say.
