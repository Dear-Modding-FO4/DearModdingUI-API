# Custom drawing

A page can hold more than settings rows: styled text, tables, plots, images, a log, and shapes. Every `ui::` call here works only inside a page function.

## Text

`ui::Text` draws text as written, so `%` and `##` are plain characters. A tone is a color by meaning that follows the player's theme.

```cpp
#include <DearModdingUI/Client.h>
#include <DearModdingUI/Draw.h>
#include <DearModdingUI/TextView.h>

#include <algorithm>
#include <array>
#include <string>
#include <vector>

namespace ui = dmui::ui;

void DrawText()
{
	ui::Text("Presets reload when the game loads.", { .tone = ui::Tone::kMuted, .wrap = true });
	ui::Text("New", { .tone = ui::Tone::kSuccess, .badge = true });

	const std::array spans{ ui::MakeSpan(0, 6, { .tone = ui::Tone::kError, .bold = true }) };
	ui::Text("Error: file not found", { .spans = spans });

	const ui::Font heading{ dmui::FontRole::kHeading };
	ui::Text("Drawn in the heading font");
}
```

Spans are sorted, do not overlap, and count bytes.

## Tables

```cpp
struct Pass
{
	std::string name;
	float milliseconds{};
};

std::vector<Pass> g_passes;

void DrawPasses()
{
	if (ui::Table table{ "passes", { .rowCount = g_passes.size(), .heightUnits = 12, .sortable = true,
			.columns = {
				{ .label = "Pass" },
				{ .label = "Milliseconds", .cell = ui::Units(8), .defaultSort = true, .descending = true } } } })
	{
		if (table.SortChanged())
		{
			std::ranges::sort(g_passes, [&](const Pass& a_left, const Pass& a_right) {
				const auto& first = table.SortDescending() ? a_right : a_left;
				const auto& second = table.SortDescending() ? a_left : a_right;
				return table.SortColumn() == 0u ? first.name < second.name : first.milliseconds < second.milliseconds;
			});
		}
		for (const auto index : table.Rows())
		{
			const ui::Id id{ index };
			table.Next();
			ui::Text(g_passes[index].name);
			table.Next({ .background = index == 0 ? 0xFF000040u : 0u });
			ui::Text(std::to_string(g_passes[index].milliseconds));
		}
	}
}
```

`Rows()` returns only the rows on screen, so a table of thousands of rows stays cheap. The host reports the sort order, and the mod sorts its own data. Sort again when the rows change.

Columns take the same cells as a layout, and a table holds up to 8. `heightUnits` scrolls the rows under a fixed header.

## Plots, progress, and links

```cpp
std::array<float, 120> g_frameTimes{};

void DrawStatus(float a_progress)
{
	const std::array budget{ ui::PlotLine{ 16.7f, 0xFFAA00FF } };
	ui::Plot("frames", g_frameTimes, { .max = 33.3f, .heightUnits = 6, .referenceLines = budget });
	ui::ProgressBar(a_progress, { .overlayText = "Compiling" });

	const std::array links{
		ui::Link{ .label = "Nexus page", .open = { .target = "https://www.nexusmods.com/fallout4" }, .icon = "globe" } };
	ui::LinkRow("links", links);
}
```

`ui::Spinner` shows work with no known length, and `ui::Faq` draws collapsible questions.

A link or `Client::OpenExternal` can open a URI, an absolute file or folder path, or a program with arguments. For a file inside the game's `Data` folder, use `DMUI_EXTERNAL_TARGET_VIRTUAL_FILE`, which finds the real file behind Mod Organizer 2. It takes the absolute path of a file that exists and is not empty. `DMUI_EXTERNAL_TARGET_VIRTUAL_FILE_PARENT` opens its folder.

## Images

The client creates an image, and `dmui::Image` releases it when destroyed. Keep it beside the page's other state.

| Call | Source | Where |
|---|---|---|
| `CreateImageFromFile` | A DDS, PNG, JPEG, BMP, GIF, or TIFF file. A relative path is under `Data`. | Any thread |
| `CreateImage` | RGBA pixels, which `Image::Update` can replace | A host callback, once the host is ready |
| `CreateImageFromD3D11` | A shader resource view on the game's device | A host callback, once the host is ready |

```cpp
dmui::Image g_banner;

void DrawBanner(dmui::Client& a_client)
{
	if (!g_banner)
		g_banner = a_client.CreateImageFromFile("Textures\\MyMod\\Banner.dds");
	if (!g_banner)
		return;
	if (!ui::Image(g_banner, { .heightUnits = 8 }) && g_banner.Info().status == DMUI_IMAGE_STATUS_FAILED)
		ui::Text("The banner could not be loaded.", { .tone = ui::Tone::kWarning });
}
```

Files decode in the background. `ui::Image` returns false and draws nothing until the image is ready. A file can be up to 64 MiB and 8192 pixels a side, and formats other than DDS must also decode to at most 64 MiB. A DDS file must hold one 2D texture without premultiplied alpha.

A mod can have 4 files loading at a time. A fifth returns an empty image, so try again on a later frame, as the sample does. Drawing an empty image disables the page. `CreateImageFromMemory` is not implemented yet and always fails.

## Popups and tooltips

```cpp
bool g_detailsOpen = false;

void DrawDetails()
{
	if (ui::Button({ .label = "Details" }))
		g_detailsOpen = true;
	if (ui::Popup popup{ "details", g_detailsOpen })
		ui::Text("Compiled 212 shaders.");

	ui::Text("Hover this line");
	if (ui::Tooltip tooltip{})
		ui::Text("A tooltip belongs to the last piece drawn.");
}
```

The host sets the popup's variable to false when the player dismisses it. Both take a `ui::Placement` to open at a screen position. A button's own `.tooltip` option covers the common case.

## Logs and long text

`dmui::TextLog` holds lines, and `ui::TextView` draws them in the monospace font with scrolling and selection.

```cpp
dmui::TextLog g_log{ 5000 };
ui::TextViewState g_logView;

void DrawLog()
{
	if (ui::Button({ .label = "Test" }))
		g_log.Add("Error: missing master.", ui::Tone::kError);
	ui::TextView("log", g_log, g_logView, { .heightUnits = 16, .followTail = true, .selectable = true });
}
```

The log keeps at most the number of lines it was given. It has no lock, so add lines from the page function only. Lines from another thread wait in the mod's own queue until the page draws.

`TextViewState` can scroll, reveal a byte offset, and select a search match. It also reports hover and clicks on spans made with an `interactiveId`.

## Shapes

`ui::Canvas` reserves a box in the page and reports the pointer on it. `ui::Draw` draws shapes in screen pixels.

```cpp
void DrawGraph()
{
	const auto area = ui::Canvas("graph", { .heightUnits = 8 });
	const auto theme = ui::Theme();

	ui::Draw([&](ui::Shapes& a_shapes) {
		a_shapes.RectFilled(area.min, area.max, theme.rowAlt, ui::Metrics().frameRounding);
		a_shapes.Line(area.At(0.0f, 0.5f), area.At(1.0f, 0.5f), theme.accent, 2.0f);
		if (area.hovered)
			a_shapes.CircleFilled(area.pointer, ui::Metrics().unit * 0.25f, theme.warning);
	});
}
```

Take colors from `ui::Theme()` and sizes from `ui::Metrics()`, so the drawing follows the player's theme and scale. `area.At(x, y)` turns fractions of the box into a position.

Shapes cover lines, rectangles, circles, triangles, Bezier curves, polylines, filled polygons, text, and images. `PushClip` needs its `PopClip` before the `Draw` call ends.

`ui::DrawTarget::kForeground` and `kBackground` draw over and under everything on screen.

`ui::Time()` is the host's frame clock for animation, and `ui::MeasureText` returns a text's size in pixels.

## Raw Dear ImGui

`DearModdingUI/ImGui.h` lets a page function call Dear ImGui directly, for something the kit has no call for. Call `ui::AcquireImGui()` first in each page function, and return when it is false. The host does not promise its theme or controller navigation there, and search does not cover it.

The mod must compile the host's exact Dear ImGui build: the docking branch at `ui::kImGuiCommit`, with `imconfig.h` unchanged. A host built from another commit refuses, tells the player, and disables the page. The mod needs a rebuild each time the host updates Dear ImGui.
