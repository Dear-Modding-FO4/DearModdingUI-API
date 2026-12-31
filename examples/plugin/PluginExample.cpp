#include <DearModdingUI/Client.h>
#include <DearModdingUI/TextView.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <string>

// A whole mod's menu: a settings page made of declared fields, a page drawn by
// hand, a console overlay opened by a key, and a button for the mod and
// for one page.
namespace
{
	namespace ui = dmui::ui;

	enum class Preset
	{
		kVanilla,
		kBleak,
		kVibrant
	};

	struct Lighting
	{
		bool godRays = true;
		float godRayIntensity = 1.0f;
		float shadowSoftness = 0.75f;
		Preset preset = Preset::kVanilla;
		uint32_t fogTint = 0x8899AAFF;
	};

	// Declared once, about the type, in the order the page shows them. A
	// field's default is that member of a fresh Lighting{}.
	const dmui::Fields<Lighting> kLightingFields{
		dmui::Section{ "sun", "Sun" },
		dmui::Bool{ "godRays", &Lighting::godRays,
			{ .label = "God rays", .help = "Shafts of light through fog and dust." } },
		dmui::Number{ "godRayIntensity", &Lighting::godRayIntensity,
			{ .label = "God ray intensity", .enabledIf = &Lighting::godRays },
			{ .min = 0, .max = 2, .format = "%.2f" } },
		dmui::Number{ "shadowSoftness", &Lighting::shadowSoftness, { .label = "Shadow softness" }, { .min = 0, .max = 1 } },

		dmui::Section{ "look", "Look" },
		dmui::Choice{ "preset", &Lighting::preset, { .label = "Preset" },
			{ { Preset::kVanilla, "Vanilla enhanced" }, { Preset::kBleak, "Bleak wasteland" }, { Preset::kVibrant, "Vibrant" } } },
		dmui::Color{ "fogTint", &Lighting::fogTint, { .label = "Fog tint" }, { .alpha = true } },
	};

	struct Console
	{
		dmui::TextLog log{ 2000 };
		ui::TextViewState view;
		dmui::TextInputValue input;
		dmui::Page page;
		bool open = false;
	};

	Lighting g_lighting;
	Console g_console;
	std::array<float, 120> g_frameMilliseconds{};

	// One per mod, for the life of the plugin.
	dmui::Client g_client{ { .id = "demo_lighting", .name = "Commonwealth Lighting",
		.version = { 1, 0 }, .icon = "sun-horizon" } };

	// The mod owns its file; write g_lighting to it here.
	void SaveLighting()
	{
		g_client.SetStatus(dmui::Severity::kSuccess, "Lighting saved.");
	}

	void DrawLighting()
	{
		ui::Text("Changes apply at once.", { .tone = ui::Tone::kMuted });
		// Every field, under its sections. An edit is saved when it ends.
		if (kLightingFields.PlaceAll(g_lighting).completed)
			SaveLighting();
		if (ui::Button({ .label = "Reset all", .icon = "arrow-counter-clockwise" }))
		{
			kLightingFields.Reset(g_lighting);
			SaveLighting();
		}
	}

	void DrawTelemetry()
	{
		ui::Plot("frames", g_frameMilliseconds, { .max = 33.3f, .heightUnits = 6, .overlayText = "Frame time, ms" });

		const auto [fastest, slowest] = std::ranges::minmax(g_frameMilliseconds);
		const std::array rows{ std::pair{ "Fastest", fastest }, std::pair{ "Slowest", slowest } };
		if (ui::Table table{ "summary", { .rowCount = rows.size(),
				.columns = { { .label = "Measure" }, { .label = "Milliseconds", .cell = ui::Units(8) } } } })
		{
			for (const auto index : table.Rows())
			{
				const ui::Id id{ index };
				table.Next();
				ui::Text(rows[index].first);
				table.Next();
				ui::Text(std::to_string(rows[index].second));
			}
		}
	}

	void SetConsoleOpen(bool a_open)
	{
		// An overlay draws while it is demanded and takes input while focused.
		// Focus needs the menu closed; CloseMenu works on this mod's pages.
		if (a_open)
			g_client.CloseMenu();
		g_console.open = a_open && g_client.SetFrameDemand(g_console.page, true) &&
			g_client.SetOverlayFocus(g_console.page, true);
		if (!g_console.open)
			g_client.SetFrameDemand(g_console.page, false);
	}

	void RunCommand(const std::string& a_command)
	{
		if (a_command == "clear")
			g_console.log.Clear();
		else if (a_command == "help")
			g_console.log.Add("Commands: help, clear");
		else
			g_console.log.Add("Unknown command: " + a_command, ui::Tone::kError);
	}

	void DrawConsole()
	{
		// A game menu or the host's menu took focus away.
		if (g_console.open && !g_client.OverlayInfo(g_console.page).focused)
			SetConsoleOpen(false);

		if (ui::Layout page{ "console", ui::kVertical, { ui::Fill(), ui::Fit() } })
		{
			page.Next();
			ui::TextView("output", g_console.log, g_console.view, { .followTail = true, .selectable = true });

			page.Next();
			const auto edit = ui::TextInput("command", g_console.input,
				{ .hint = "Command", .captureCancel = true, .keepFocusOnSubmit = true, .requestFocus = true });
			// The input always has focus, so Escape reaches it and not the overlay.
			if (edit.canceled)
				SetConsoleOpen(false);
			if (edit.submitted && !g_console.input.Empty())
			{
				g_console.log.Add("> " + g_console.input.Text(), ui::Tone::kAccent);
				RunCommand(g_console.input.Take());
			}
		}
	}
}

// Call from F4SE's kPostPostLoad message.
void InitializeDearModdingUI()
{
	// Fails when the host is not installed, or is older than this kit.
	if (!g_client.Connect())
		return;

	// Pages and categories are added now, before the game loads its data.
	g_client.AddCategory({ .id = "tools", .name = "Tools", .icon = "wrench" });
	g_client.AddPage({ .id = "lighting", .name = "Lighting", .summary = "Sun, shadows, and color.", .icon = "sun" },
		DrawLighting, kLightingFields);
	const auto telemetry = g_client.AddPage({ .id = "telemetry", .name = "Telemetry", .category = "tools", .icon = "chart-line" }, DrawTelemetry);
	g_console.page = g_client.AddOverlay({ .id = "console", .name = "Console" }, DrawConsole,
		{ .anchor = dmui::Anchor::kFree, .offset = { 1.5f, 1.5f }, .size = { 34, 15 }, .minimumSize = { 17, 7.5f },
			.opacity = 0.94f, .allowArrangement = true });

	// A chord makes an action something the player can rebind.
	g_client.AddAction({ .id = "demo_lighting.console", .name = "Toggle console", .chord = "Grave" },
		[](const dmui::ActionEvent& a_event) {
			if (a_event.pressed)
				SetConsoleOpen(!g_console.open);
		});
	g_client.AddAction({ .id = "demo_lighting.reload", .name = "Reload presets", .icon = "arrow-clockwise",
		.tooltip = "Reads the preset files again.", .titleBar = true },
		[](const dmui::ActionEvent&) {
			g_client.PostNotification({ .message = "Lighting presets reloaded.", .severity = dmui::Severity::kSuccess });
		});

	g_client.AddAction({ .id = "demo_lighting.clear_graph", .name = "Clear graph", .icon = "eraser",
		.page = telemetry },
		[](const dmui::ActionEvent&) { g_frameMilliseconds.fill(0); });

	// Once per frame, menu open or closed.
	g_client.AddFrameObserver([] {
		static auto s_last = std::chrono::steady_clock::now();
		const auto now = std::chrono::steady_clock::now();
		std::ranges::rotate(g_frameMilliseconds, g_frameMilliseconds.begin() + 1);
		g_frameMilliseconds.back() = std::chrono::duration<float, std::milli>(now - s_last).count();
		s_last = now;
	});
}
