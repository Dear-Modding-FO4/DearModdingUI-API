#include <DearModdingUI/Client.h>

#include <array>
#include <cstddef>
#include <string>
#include <vector>

// A mod's startup and its host calls, written the way the kit is meant to be
// used, so a change that breaks an author's code breaks here first.
namespace
{
	namespace ui = dmui::ui;

	struct Settings
	{
		bool enabled = true;
		float strength = 1.0f;
	};

	const dmui::Fields<Settings> kSettingsFields{
		dmui::Bool{ "enabled", &Settings::enabled, { .label = "Enabled" } },
		dmui::Number{ "strength", &Settings::strength, { .label = "Strength" }, { .min = 0, .max = 2 } },
	};
	const dmui::Fields<Settings> kAdvancedFields{
		dmui::Bool{ "advanced.enabled", &Settings::enabled, { .label = "Enabled" } },
	};

	struct Alias
	{
		std::string name;
		dmui::Action action;
	};

	struct Console
	{
		dmui::Page page;
		bool open = false;
	};

	Settings g_settings;
	Console g_console;
	dmui::Page g_settingsPage;
	dmui::Action g_reload;
	dmui::Image g_logo;
	dmui::Image g_preview;
	dmui::DialogSession g_rename;
	std::vector<uint32_t> g_previewPixels(64 * 64);

	dmui::Client g_client{ { .id = "mymod", .name = "My Mod", .version = { 1, 2 }, .icon = "wrench",
		.onReady = [] { g_preview = g_client.CreateImage({ .width = 64, .height = 64,
			.data = g_previewPixels.data(), .byteCount = g_previewPixels.size() * 4 }); },
		.onUnavailable = [](DMUI_UnavailableReason) {} } };

	void SetConsoleOpen(bool a_open)
	{
		g_console.open = a_open;
		g_client.SetFrameDemand(g_console.page, a_open);
		if (a_open && g_client.SetOverlayFocus(g_console.page, true) == DMUI_RESULT_BUSY)
			g_client.PostNotification({ .message = "Close the menu first.", .severity = dmui::Severity::kWarning });
	}

	void DrawConsole()
	{
		if (g_console.open && !g_client.OverlayInfo(g_console.page).focused)
			SetConsoleOpen(false);
		ui::Text("console");
	}

	void DrawSettings()
	{
		if (kSettingsFields.PlaceAll(g_settings).completed)
			g_client.SetStatus(dmui::Severity::kSuccess, "Saved.");
		ui::Image(g_logo);
		if (g_preview.Info().status == DMUI_IMAGE_STATUS_READY)
			g_preview.Update({ .width = 64, .height = 64, .data = g_previewPixels.data(), .byteCount = g_previewPixels.size() * 4 });

		if (ui::Button({ .label = "Rename" }))
		{
			const auto opened = g_rename.Open(g_client,
				{ .title = "Rename the preset", .acceptLabel = "Rename", .cancelLabel = "Cancel", .textBytes = 64, .hint = "Name" },
				[](std::string_view a_name) -> std::optional<std::string> {
					if (a_name.empty())
						return "A name is required.";
					return std::nullopt;
				});
			if (!opened)
				g_client.ReportDiagnostic({ .summary = "The rename dialog did not open.", .detail = opened.Name() });
		}
		g_rename.Poll();
		if (ui::Button({ .label = "Website" }))
			g_client.OpenExternal({ .target = "https://example.com" });
		if (const auto glyph = g_client.ResolveIconGlyph("gear", "Settings"))
			ui::Text(g_client.ResolveText("$MyMod_Hint").value_or("Hint"));
	}

	[[maybe_unused]] void Initialize()
	{
		if (!g_client.Connect())
			return;

		g_client.AddCategory({ .id = "tools", .name = "Tools", .icon = "wrench" });
		g_settingsPage = g_client.AddPage({ .id = "settings", .name = "Settings", .category = "tools",
			.summary = "Everything the mod does.", .sortKey = 1 }, DrawSettings, kSettingsFields, kAdvancedFields);
		g_client.AddPage({ .id = "about", .name = "About" }, [] { ui::Text("About"); });
		g_console.page = g_client.AddOverlay({ .id = "console", .name = "Console" }, DrawConsole,
			{ .anchor = dmui::Anchor::kFree, .offset = { 32, 32 }, .size = { 720, 320 }, .allowArrangement = true });

		g_reload = g_client.AddAction({ .id = "mymod.reload", .name = "Reload shaders",
			.icon = "arrows-clockwise", .toolbar = true, .chord = "Ctrl+R" },
			[](dmui::ActionEvent a_event) {
				if (a_event.pressed)
					g_client.RevealField(g_settingsPage, "strength");
			});
		g_client.AddAction({ .id = "mymod.console", .name = "Toggle console", .chord = dmui::kUnbound,
			.context = dmui::ActionContext::kGameplayUnobstructed },
			[](const dmui::ActionEvent& a_event) {
				if (a_event.pressed && a_event.fromKey)
					SetConsoleOpen(!g_console.open);
			});
		g_client.SetActionEnabled(g_reload, g_client.ActionBinding(g_reload).state == DMUI_ACTION_BINDING_BOUND);

		g_client.AddFrameObserver([] {
			if (g_client.State().menuVisible == 0 && g_client.AbiMinor() == 0)
				g_client.ResetOverlay(g_console.page);
		});
		g_client.AddPageActivityObserver([](const dmui::PageActivity& a_activity) {
			if (a_activity.kind == dmui::PageActivityKind::kActivated && a_activity.active == g_settingsPage)
				g_client.SelectPage(g_settingsPage);
		});

		g_logo = g_client.CreateImageFromFile("Interface/MyMod/logo.png");
		const std::array<std::byte, 4> encoded{};
		auto fromMemory = g_client.CreateImageFromMemory(encoded);
		auto fromView = g_client.CreateImageFromD3D11(nullptr);
		fromMemory.Release();
		g_client.ConfigureOverlay(g_console.page, { .opacity = 0.9f });
		g_client.AttachSwapChain(nullptr);
	}

	// Actions come and go at any time, from any thread.
	[[maybe_unused]] void OnAliasCreated(Alias& a_alias)
	{
		a_alias.action = g_client.AddAction({ .id = "mymod.alias." + a_alias.name, .name = a_alias.name,
			.chord = dmui::kUnbound }, [&a_alias](dmui::ActionEvent a_event) {
				if (a_event.pressed)
					g_client.RemoveAction(a_alias.action);
			});
	}
}
