# Preview a menu

The preview is a Windows program that draws a mod's menu without the game. It is the DearModdingUI host in a desktop window, so the menu looks and works as it does in Fallout 4.

Download `DearModdingUI-Preview-<version>.zip` from the [DearModdingUI releases](https://github.com/Dear-Modding-FO4/DearModdingUI/releases) and extract it anywhere.

## Build the menu as a DLL

The preview cannot load the plugin itself, because the plugin needs the game. Build the menu's source into a second DLL that exports one function:

```cpp
#include "Menu.h"

// The preview calls this in place of F4SE's kPostPostLoad.
extern "C" __declspec(dllexport) void DMUI_LoadPreview()
{
	InitializeMenu();
}
```

Put this in a file that the plugin does not compile, such as `preview/Preview.cpp`. The DLL holds only the menu and this file, so the file also defines a stand-in for every other function of the mod that the menu calls. A function that stores settings has to store them, or a change does not show:

```cpp
#include <functional>

struct Settings
{
	bool enabled = true;
};

Settings g_previewSettings;

Settings GetSettings() { return g_previewSettings; }
void SetSettings(const Settings& a_settings) { g_previewSettings = a_settings; }
bool SaveSettings(const Settings&) { return true; }
void QueueOnMainThread(std::function<void()> a_task) { a_task(); }
```

This works when the menu's source includes no `RE` or `F4SE` header. Move such code behind functions of the mod, and keep them in another file.

With xmake, add a target beside the plugin's:

```lua
target("my-mod-preview", function()
    set_kind("shared")
    set_default(false)
    set_languages("c++23")
    add_deps("dearmoddingui-api")
    add_files("src/Menu.cpp", "preview/Preview.cpp")
end)
```

With another build system, compile the same files as C++23 into a DLL, with `cl /LD` for example. The [example plugin](../examples/plugin/README.md) has no game code, so its own `example-plugin.dll` opens in the preview.

## Run it

```powershell
xmake build my-mod-preview
.\dmui-preview.exe path\to\my-mod-preview.dll
```

The window opens at three quarters of the screen, and after that at the size and place it last had. The menu opens on the mod's first page. The mouse, the keyboard, a controller, the mod's hotkeys, and the host's own Settings page all work. `End` opens and closes the menu. Close the preview before rebuilding, because it keeps the DLL open.

The preview reads its files from the `Data` folder beside it. Copy the mod's translation files to `Data\Interface\Translations`.

## Take a picture

`--screenshot` draws the menu without a window, saves a PNG, and exits. An agent can use it to look at its own work.

```powershell
.\dmui-preview.exe my-mod-preview.dll --page my_mod/general --width 1920 --height 1080 --screenshot general.png
```

| Option | Does |
|---|---|
| `--page <client id>/<page id>` | Opens one page |
| `--host-page health` | Opens the Health page, which names a call that failed |
| `--width <n>`, `--height <n>` | Sets the size of the picture, 3840 by 2160 without them |
| `--frames <n>` | Draws `n` frames first, 60 to a second. The default of 90 lets animations end, and `--click` and the options after it take 10 each. |
| `--click <x,y>`, `--type <text>`, `--key <name>` | Uses the menu before the picture, in the order given. The position is in pixels of the picture. |
| `--press-action <action id>` | Runs an action, such as one that opens an overlay |
| `--language <code>` | Uses that language's translation files |
| `--backdrop <image>` | Shows a game screenshot behind the menu |

`--help` lists the rest.

## What it does not show

The stand-ins replace the game, so the preview does not show whether a setting changes anything in Fallout 4. Test that in the game.
