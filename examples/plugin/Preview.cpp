// The preview calls this in place of F4SE's kPostPostLoad. A mod keeps this
// file, and stand-ins for its game calls, out of the plugin itself.
void InitializeDearModdingUI();

extern "C" __declspec(dllexport) void DMUI_LoadPreview()
{
	InitializeDearModdingUI();
}
