---
name: move-from-abi-2
description: Move a Fallout 4 mod's DearModdingUI menu from the ABI 2 kit to ABI 3. Use when a mod stops compiling after its dearmoddingui-api or CommonLibF4 update, or when asked to update a dmui menu to ABI 3.
---

# Move a menu from ABI 2 to ABI 3

Paths below are inside the kit, the folder that holds `include/DearModdingUI/Client.h`. A mod already built for ABI 2 keeps working on an ABI 3 host, so moving is a choice and can wait.

Read `docs/moving-from-abi-2.md` first. Its tables name the new call for each old one. Then read `docs/settings-pages.md`, because most of the work is there.

## 1. List what the menu does

Before changing code, list from the old source:

- Every page, overlay, category, hotkey, and toolbar button, with its id.
- Every setting: id, label, help, type, limits, default, and what happens when it changes.
- When the mod saves, and what its Apply and Revert did.

This list is the test at the end. Every line must still be there or be reported as dropped.

## 2. Update the kit and move one page at a time

1. Update the kit or CommonLibF4 until `DMUI_ABI_MAJOR` in `API.h` is 3. Do not edit the kit.
2. Move the client, categories, and page registration.
3. Move each page's settings to a `dmui::Fields` list that edits the mod's own struct.
4. Move hand-drawn pages with the drawing table.
5. Move hotkeys and toolbar buttons to `AddAction`.

Rewrite a page from what it does. A call-by-call translation keeps layout code that the host now owns.

- Drop `SameLine`, item widths, column setup, spacing, and pushed colors. Use `ui::Field` for a label with controls, and `ui::Layout` for cells on one line.
- Drop drafts, Apply, and Revert. Edit the live struct, apply on `changed`, and save on `completed`.
- Drop default text passed to `Localize`. Put it in `<client id>_en.txt` and pass the `$key` as the label.
- Move drawing out of action callbacks. They run on the render thread but may not draw.

## 3. Keep what players have saved

- Keep the client id, page ids, and the mod's settings file as they are.
- Keep the id of each hotkey, because the player's binding is saved under it.
- Put the client id in front of a toolbar button's id, as in `my_mod.reload`. Action ids are now unique across all mods, and a button never had a saved binding.
- Keep translation keys.

## 4. Watch for changes the compiler does not catch

- Times are seconds. A notification of `5000` was milliseconds.
- Overlay sizes and offsets are in units. Divide old pixels by 21 (the unit at 1080p), and use `Measure::kPixels` only for a position worked out from the screen size.
- A `ChoiceOption` still compiles with its old key, which now shows as a tooltip. Remove the key.
- Drop the `##` prefix from old control ids.
- `SetFrameDemand` is a switch. Remove counting around it.
- A mod has one title bar button. A second action with `.titleBar` is refused with `INVALID_DESCRIPTOR`, so give each other toolbar button a `.page`.

## 5. Check it

Build with the mod's own build command, then go through the list from step 1. Report each line as moved, changed, or dropped, with the reason.

Then look at each page with the preview, as `docs/preview.md` shows: build the menu as a DLL, take a picture of the page, and open the picture. A page that fails is disabled, and the Health page names the failed call.

The preview has no game. Ask the user to check in Fallout 4 that the settings, hotkeys, and overlays still work.
