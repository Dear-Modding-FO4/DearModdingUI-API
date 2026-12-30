# Example F4SE plugin

`PluginExample.cpp` is a whole mod's menu written with the header-only kit. It links no host binary: `Client::Connect` finds `DearModdingUI.dll` at run time, from F4SE's `kPostPostLoad`.

It shows:

- **A settings page from declared fields.** `Fields<Lighting>` lists the settings once; `PlaceAll` draws them under their sections, and `Reset` writes the defaults.
- **A page drawn by hand**, with a plot and a table.
- **A console overlay**: a `TextLog`, a `TextView`, and a `TextInput`, opened by a key the player can rebind.
- **A title bar button** that posts a notification, and a button on one page.
- **A frame observer** that samples frame times while the game runs.

`Preview.cpp` lets the [preview](../../docs/preview.md) show the menu without the game. The example has no game code, so the plugin DLL itself opens in the preview. A real mod builds a second DLL.

Build it with xmake:

```powershell
xmake build example-plugin
```
