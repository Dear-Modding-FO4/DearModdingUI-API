#pragma once

#include <DearModdingUI/UI.h>

#include <imgui.h>

// The hatch: raw Dear ImGui inside a page function, for what the kit has no
// call for. The host lends its context and allocator and promises nothing
// about what is drawn with them: no theme, no controller navigation, no search.
//
//   void DrawNodeEditor()
//   {
//       if (!ui::AcquireImGui())
//           return;
//       ImGui::Text("Anything Dear ImGui can do.");
//   }
//
// - This is the only kit header that includes Dear ImGui. The mod compiles its
//   own copy, and it must be the host's exact build: the docking branch at
//   kImGuiCommit, with imconfig.h as shipped.
// - A host built from another commit refuses, tells the player, and the page
//   is disabled. Rebuild the mod when kImGuiCommit changes.

#if IMGUI_VERSION_NUM != 19300 || !defined(IMGUI_HAS_DOCK)
#error "DearModdingUI/ImGui.h needs Dear ImGui's docking branch at dmui::ui::kImGuiCommit"
#endif

// From imgui_internal.h, which this header keeps out of the mod.
IMGUI_API void ImTextInitClassifiers();

namespace dmui::ui
{
	// The Dear ImGui commit the host is built from.
	inline constexpr const char* kImGuiCommit{ DMUI_IMGUI_COMMIT };

	// Makes ImGui:: calls work until the page function returns. False where
	// nothing draws now, as in a closed section, and when the host refused,
	// which also fails the page: make no ImGui:: call then.
	[[nodiscard]] inline bool AcquireImGui() noexcept
	{
		auto request = detail::Sized<DMUI_ImGuiRequest>();
		request.ioSize = sizeof(ImGuiIO);
		request.styleSize = sizeof(ImGuiStyle);
		request.vec2Size = sizeof(ImVec2);
		request.vec4Size = sizeof(ImVec4);
		request.drawVertSize = sizeof(ImDrawVert);
		request.drawIdxSize = sizeof(ImDrawIdx);
		request.version = IMGUI_VERSION;
		request.commit = kImGuiCommit;
		auto access = detail::Sized<DMUI_ImGuiAccess>();
		const auto result = checked::AcquireImGui(&request, &access);
		detail::Record(result, "acquireImGui");
		if (result != DMUI_RESULT_OK || !access.context)
			return false;
		// The mod's copy of Dear ImGui has its own globals; these fill them.
		ImGui::SetAllocatorFunctions(access.allocate, access.free, access.allocatorUserData);
		ImGui::SetCurrentContext(static_cast<ImGuiContext*>(access.context));
		// Only a font atlas fills the word breaks, and the host's copy made it.
		ImTextInitClassifiers();
		return true;
	}
}
