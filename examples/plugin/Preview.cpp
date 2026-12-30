// The preview calls this in place of F4SE's kPostPostLoad.
void InitializeDearModdingUI();

extern "C" __declspec(dllexport) void DMUI_LoadPreview()
{
	InitializeDearModdingUI();
}
