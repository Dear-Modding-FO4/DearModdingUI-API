<div align="center">

# DearModdingUI API

**Client-facing C ABI and header-only C++ integration library for DearModdingUI.**

Fallout 4 F4SE plugins use it to add settings pages, overlays, and hotkeys
to the shared [DearModdingUI](https://github.com/Dear-Modding-FO4/DearModdingUI) menu.

<br>

[![CI](https://img.shields.io/github/actions/workflow/status/Dear-Modding-FO4/DearModdingUI-API/xmake.yml?branch=main&style=for-the-badge&label=CI&logo=githubactions&logoColor=white)](https://github.com/Dear-Modding-FO4/DearModdingUI-API/actions/workflows/xmake.yml)
[![License](https://img.shields.io/badge/license-GPL--3.0-blue?style=for-the-badge)](LICENSE)
[![C++23](https://img.shields.io/badge/C%2B%2B-23-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)](xmake.lua)

</div>

## Example

```cpp
#include <DearModdingUI/Client.h>

struct Settings
{
	bool enabled = true;
	float scale = 1.0f;
};

const dmui::Fields<Settings> kFields{
	dmui::Bool{ "enabled", &Settings::enabled, { .label = "Enabled" } },
	dmui::Number{ "scale", &Settings::scale, { .label = "Scale" }, { .min = 0.5f, .max = 2 } },
};

Settings g_settings;
dmui::Client g_client{ { .id = "my_mod", .name = "My Mod", .version = { 1, 0 } } };

// Call from F4SE's kPostPostLoad message.
void InitializeMenu()
{
	if (!g_client.Connect())
		return;
	g_client.AddPage({ .id = "general", .name = "General" }, [] { kFields.PlaceAll(g_settings); }, kFields);
}
```

The kit is header-only C++23. A mod links no DLL and does not compile Dear ImGui.

## Guide

| Page | Covers |
|---|---|
| [Getting started](docs/getting-started.md) | Adding the kit, the first page, threads, failures, units, translation, icons, versions |
| [Settings pages](docs/settings-pages.md) | Declared fields, saving, hand-written rows, layout, dialogs |
| [Custom drawing](docs/custom-drawing.md) | Text, tables, plots, images, logs, shapes, raw Dear ImGui |
| [Overlays and hotkeys](docs/overlays-and-hotkeys.md) | Windows over the game, focus, actions, key names, notifications |
| [Preview a menu](docs/preview.md) | Seeing a menu without the game |
| [Moving from ABI 2](docs/moving-from-abi-2.md) | What each ABI 2 call became |

[`examples/plugin`](examples/plugin/) is a complete mod menu that compiles in CI.

The comments in the headers are the exact reference for each call.

| Header | Holds |
|---|---|
| `Client.h` | The client, declared fields, and `dmui::ui` controls. Most mods include only this. |
| `Fields.h`, `UI.h`, `TextInput.h` | The options of each field and control. `Client.h` includes them. |
| `Draw.h` | Shapes |
| `TextView.h` | The log and the text view |
| `ImGui.h` | Raw Dear ImGui access |
| `API.h`, `CUIAPI.h` | The C ABI under the C++ kit |

Coding agents start from [`AGENTS.md`](AGENTS.md). [`skills`](skills/) holds two agent skills, [`add-menu`](skills/add-menu/SKILL.md) and [`move-from-abi-2`](skills/move-from-abi-2/SKILL.md). Copy them into the skills folder that your agent reads, or tell it to follow the file.

## Changing the ABI

`API.h` declares the host table, and `schema/ui-contract.json` declares the drawing table. The version is `DMUI_ABI_MAJOR.DMUI_ABI_MINOR`.

- A minor only appends: table slots, fields at the end of a struct that starts with `structSize`, and new types, constants, and result codes.
- A major is the only place for removals and changes. A mod needs source changes to move to it.
- From DearModdingUI 1.0, a host serves its current major and the one before it.

`Tools/generate-ui-contract.py` writes `CUIAPI.h`, `UIChecked.generated.h`, and the host's bindings. It compares both tables with `schema/ui-contract.manifest.json`, the last published version, and rejects a change the version number does not allow. Pass `--update-baseline` to record a new version. Never edit a generated header.

## Building and testing

```powershell
xmake build api-header-checks
xmake build kit-tests
xmake run kit-tests
xmake build example-plugin
python Tests/test-ui-contract-generator.py
```

## License

DearModdingUI-API is licensed under GPL-3.0. See [LICENSE](LICENSE).
