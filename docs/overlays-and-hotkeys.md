# Overlays and hotkeys

An overlay is a window over the game, such as a frame counter or a console. An action is a command the player runs from a key, a button, or search.

## Add an overlay

```cpp
#include <DearModdingUI/Client.h>

#include <string>

namespace ui = dmui::ui;

dmui::Client g_client{ { .id = "my_mod", .name = "My Mod", .version = { 1, 0 } } };
dmui::Page g_counter;
float g_framesPerSecond = 0.0f;

void DrawCounter()
{
	ui::Text(std::to_string(static_cast<int>(g_framesPerSecond)) + " FPS");
}

void AddCounter()
{
	g_counter = g_client.AddOverlay({ .id = "counter", .name = "Frame counter" }, DrawCounter,
		{ .anchor = dmui::Anchor::kTopRight, .offset = { 1, 1 }, .opacity = 0.8f, .allowArrangement = true });
	g_client.SetFrameDemand(g_counter, true);
}
```

`SetFrameDemand` is the overlay's on and off switch. While it is on, the overlay draws every frame, with the menu open or closed.

`offset` is the distance from the anchored corner. `offset` and `size` are in units, so the overlay looks alike at every resolution. Set `.measure = dmui::Measure::kPixels` for a position worked out from the screen size.

`Anchor::kFree` and `Anchor::kScreenPosition` use `offset` as the window's top-left corner.

`allowArrangement` lets the player move and resize the overlay while it has focus or the menu is open. A `kScreenPosition` overlay cannot be moved, and one with `.border = false` cannot be resized. A moved overlay keeps its anchor, so it stays near the same corner at every resolution. The host saves the arrangement and uses it in place of the mod's defaults until `ResetOverlay` clears it.

`OverlayInfo` reports where the overlay is, in pixels, and whether it is visible.

## Take the keyboard and mouse

An overlay takes no input until it has focus. Focus blocks the game's input and shows the cursor. It also pauses the game unless the player turned on FallSouls mode.

Set `.keepGameRunning` on an overlay that needs the game to move, such as a weather editor. The game's controls stay blocked, so the player can be attacked meanwhile. A host older than ABI 3.1 still pauses.

```cpp
dmui::Page g_console;
bool g_consoleOpen = false;

void SetConsoleOpen(bool a_open)
{
	if (a_open)
		g_client.CloseMenu();
	g_consoleOpen = a_open && g_client.SetFrameDemand(g_console, true) && g_client.SetOverlayFocus(g_console, true);
	if (!g_consoleOpen)
		g_client.SetFrameDemand(g_console, false);
}

void DrawConsole()
{
	if (g_consoleOpen && !g_client.OverlayInfo(g_console).focused)
		SetConsoleOpen(false);
	ui::Text("Console");
}
```

Turn frame demand on first, because focus needs it. `OverlayInfo` reports `focused` as soon as `SetOverlayFocus` succeeds, so the check in `DrawConsole` is safe on the first frame. `SetOverlayFocus` returns `BUSY` while the menu is open or another overlay has focus.

`CloseMenu` closes the menu while one of the mod's own pages is open, so a button there can open the overlay at once. On any other page it returns `BUSY`, and the menu stays open. To go back when the overlay closes, call `SelectPage` with the page the player came from. Go back only when the mod or the player closed the overlay, which is `focusEndReason` `RELEASED` or `CANCELED`. On a host older than ABI 3.1, `CloseMenu` returns `UNSUPPORTED_ABI`.

Focus ends when the mod releases it, the player presses Escape, the menu opens, a game load interrupts it, or the overlay fails. `OverlayInfo().focusEndReason` says which. While a text input is active or a popup is open, Escape leaves that first. An input that sets `.requestFocus` every frame also needs `.captureCancel`, and the mod closes the overlay when the input reports `canceled`.

`ui::Pointer()` reports clicks and wheel input that landed on no window while the overlay has focus. Use it to pick objects in the world.

The [example plugin](../examples/plugin/PluginExample.cpp) has a complete console with a log and a command input.

## Add an action

```cpp
void AddActions()
{
	g_client.AddAction({ .id = "my_mod.console", .name = "Toggle console", .chord = "Ctrl+Grave" },
		[](const dmui::ActionEvent& a_event) {
			if (a_event.pressed)
				SetConsoleOpen(!g_consoleOpen);
		});
	g_client.AddAction({ .id = "my_mod.reload", .name = "Reload presets", .icon = "arrow-clockwise", .titleBar = true },
		[](const dmui::ActionEvent&) {
			g_client.PostNotification({ .message = "Presets reloaded.", .severity = dmui::Severity::kSuccess });
		});
}
```

Every action appears in the menu's search. `.titleBar` adds a button to the menu's title bar while the mod is open. A mod has one, for what matters on all its pages. `.page` adds a button beside that page's title, and a page can have several. `.chord` adds a key the player can rebind on the host's Settings page. Pass `dmui::kUnbound` to allow a binding without a default key.

An action id has at least two parts joined by dots, and it is unique across all mods. The player's binding is saved under that id, so keep it stable.

A key sends one press and one release. Buttons and search send only a press. The callback runs on the render thread and must not draw.

`context` limits when the key works:

| Context | The key works |
|---|---|
| `kAlways` | Always |
| `kHostInputInactive` | While the menu is closed and no overlay or dialog has focus |
| `kGameplayUnobstructed` | As above, and while no game menu is open |

A key that also closes a focused overlay needs `kAlways`, the default.

While the player edits a text field, the field gets `Ctrl` with `A`, `C`, `V`, `X`, `Y`, or `Z`, and `Ctrl+Shift+Z`. No action runs.

`ActionBinding` returns the current key, which can differ from the suggested one or be empty. `SetActionEnabled` greys out the action, and `RemoveAction` removes it.

## Name keys

A chord is `Shift`, `Ctrl`, and `Alt` in any combination, then one to three keys, joined by `+`. Names follow the US layout.

| Keys | Names |
|---|---|
| Letters, digits, function keys | `A`, `5`, `F1` to `F15` |
| Navigation | `Up`, `Down`, `Left`, `Right`, `Home`, `End`, `PageUp`, `PageDown`, `Insert`, `Delete` |
| Punctuation | `Grave`, `Minus`, `Equals`, `LeftBracket`, `RightBracket`, `Backslash`, `Semicolon`, `Apostrophe`, `Comma`, `Period`, `Slash` |
| Editing | `Space`, `Tab`, `Enter`, `Backspace` |
| Number pad | `Numpad0` to `Numpad9`, `NumpadAdd`, `NumpadSubtract`, `NumpadMultiply`, `NumpadDivide`, `NumpadDecimal`, `NumpadEnter` |
| Mouse | `Mouse3` to `Mouse8`, `WheelUp`, `WheelDown` |
| Controller, for a `Key` field with `.gamepad` | `PadUp`, `PadDown`, `PadLeft`, `PadRight`, `PadStart`, `PadBack`, `PadLS`, `PadRS`, `PadLB`, `PadRB`, `PadLT`, `PadRT`, `PadA`, `PadB`, `PadX`, `PadY` |

`Escape`, `Mouse1`, and `Mouse2` belong to the menu. An action also cannot use the key that opens the menu, which is `End` unless the player changed it. The player can assign a controller chord to any bindable action.

`ui::Shortcut("Ctrl+L")` checks a chord inside a page function, for a key that matters only on that page. It takes modifiers and one keyboard key, and any other chord disables the page.

## Watch frames and pages

`AddFrameObserver` runs a callback once per frame before the host draws, with the menu open or closed. `AddPageActivityObserver` reports when the player enters, switches between, or leaves the mod's pages. Closing the menu counts as leaving, so a live preview can end there. Neither may draw, and neither can be removed.

## Tell the player

| Call | Shows |
|---|---|
| `SetStatus` | A line at the bottom of the menu. Every mod shares it, and a new status replaces the old one. Warnings and errors otherwise stay until dismissed. |
| `PostNotification` | A toast over the game, for 0.25 to 30 seconds. A repeat of the newest one is counted on it. |
| `ReportDiagnostic` | A lasting entry on the host's Health page. The host keeps 16 different reports per mod. |

All three work from any thread.
