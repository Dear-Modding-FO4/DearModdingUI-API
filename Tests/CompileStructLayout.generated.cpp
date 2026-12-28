// Generated from DearModdingUI/API.h; do not edit.

#include <DearModdingUI/API.h>

#include <cstddef>

// A struct that ended in padding would let a later minor add a field
// without changing its size, which structSize could not report.
static_assert(offsetof(DMUI_HostReadyInfo, abiMajor) + sizeof(DMUI_HostReadyInfo::abiMajor) == sizeof(DMUI_HostReadyInfo));
static_assert(offsetof(DMUI_PageActivityInfo, activePage) + sizeof(DMUI_PageActivityInfo::activePage) == sizeof(DMUI_PageActivityInfo));
static_assert(offsetof(DMUI_ActionEvent, action) + sizeof(DMUI_ActionEvent::action) == sizeof(DMUI_ActionEvent));
static_assert(offsetof(DMUI_ClientDescriptor, bridgeSourceLabel) + sizeof(DMUI_ClientDescriptor::bridgeSourceLabel) == sizeof(DMUI_ClientDescriptor));
static_assert(offsetof(DMUI_CategoryDescriptor, icon) + sizeof(DMUI_CategoryDescriptor::icon) == sizeof(DMUI_CategoryDescriptor));
static_assert(offsetof(DMUI_PageDescriptor, userData) + sizeof(DMUI_PageDescriptor::userData) == sizeof(DMUI_PageDescriptor));
static_assert(offsetof(DMUI_ActionDescriptor, contextPolicy) + sizeof(DMUI_ActionDescriptor::contextPolicy) == sizeof(DMUI_ActionDescriptor));
static_assert(offsetof(DMUI_ActionBindingInfo, chord) + sizeof(DMUI_ActionBindingInfo::chord) == sizeof(DMUI_ActionBindingInfo));
static_assert(offsetof(DMUI_FrameObserverDescriptor, userData) + sizeof(DMUI_FrameObserverDescriptor::userData) == sizeof(DMUI_FrameObserverDescriptor));
static_assert(offsetof(DMUI_PageActivityObserverDescriptor, userData) + sizeof(DMUI_PageActivityObserverDescriptor::userData) == sizeof(DMUI_PageActivityObserverDescriptor));
static_assert(offsetof(DMUI_HostStateInfo, menuVisible) + sizeof(DMUI_HostStateInfo::menuVisible) == sizeof(DMUI_HostStateInfo));
static_assert(offsetof(DMUI_TextBuffer, userData) + sizeof(DMUI_TextBuffer::userData) == sizeof(DMUI_TextBuffer));
static_assert(offsetof(DMUI_TextSpan, userId) + sizeof(DMUI_TextSpan::userId) == sizeof(DMUI_TextSpan));
static_assert(offsetof(DMUI_TextOptions, tone) + sizeof(DMUI_TextOptions::tone) == sizeof(DMUI_TextOptions));
static_assert(offsetof(DMUI_TextInputOptions, styleUserData) + sizeof(DMUI_TextInputOptions::styleUserData) == sizeof(DMUI_TextInputOptions));
static_assert(offsetof(DMUI_TextInputState, caretPosition) + sizeof(DMUI_TextInputState::caretPosition) == sizeof(DMUI_TextInputState));
static_assert(offsetof(DMUI_TextViewDescriptor, heightUnits) + sizeof(DMUI_TextViewDescriptor::heightUnits) == sizeof(DMUI_TextViewDescriptor));
static_assert(offsetof(DMUI_TextViewState, events) + sizeof(DMUI_TextViewState::events) == sizeof(DMUI_TextViewState));
static_assert(offsetof(DMUI_FieldDescriptor, help) + sizeof(DMUI_FieldDescriptor::help) == sizeof(DMUI_FieldDescriptor));
static_assert(offsetof(DMUI_FieldFeedback, message) + sizeof(DMUI_FieldFeedback::message) == sizeof(DMUI_FieldFeedback));
static_assert(offsetof(DMUI_FieldSection, title) + sizeof(DMUI_FieldSection::title) == sizeof(DMUI_FieldSection));
static_assert(offsetof(DMUI_FieldDeclaration, acceptedMaximum) + sizeof(DMUI_FieldDeclaration::acceptedMaximum) == sizeof(DMUI_FieldDeclaration));
static_assert(offsetof(DMUI_FieldOptions, feedback) + sizeof(DMUI_FieldOptions::feedback) == sizeof(DMUI_FieldOptions));
static_assert(offsetof(DMUI_FieldResult, reset) + sizeof(DMUI_FieldResult::reset) == sizeof(DMUI_FieldResult));
static_assert(offsetof(DMUI_SectionDescriptor, icon) + sizeof(DMUI_SectionDescriptor::icon) == sizeof(DMUI_SectionDescriptor));
static_assert(offsetof(DMUI_ToggleDescriptor, label) + sizeof(DMUI_ToggleDescriptor::label) == sizeof(DMUI_ToggleDescriptor));
static_assert(offsetof(DMUI_ToggleResult, completed) + sizeof(DMUI_ToggleResult::completed) == sizeof(DMUI_ToggleResult));
static_assert(offsetof(DMUI_NumericDescriptor, stepOrigin) + sizeof(DMUI_NumericDescriptor::stepOrigin) == sizeof(DMUI_NumericDescriptor));
static_assert(offsetof(DMUI_NumericResult, value) + sizeof(DMUI_NumericResult::value) == sizeof(DMUI_NumericResult));
static_assert(offsetof(DMUI_VectorDescriptor, stepOrigin) + sizeof(DMUI_VectorDescriptor::stepOrigin) == sizeof(DMUI_VectorDescriptor));
static_assert(offsetof(DMUI_VectorResult, values) + sizeof(DMUI_VectorResult::values) == sizeof(DMUI_VectorResult));
static_assert(offsetof(DMUI_ChoiceOption, tooltip) + sizeof(DMUI_ChoiceOption::tooltip) == sizeof(DMUI_ChoiceOption));
static_assert(offsetof(DMUI_ChoiceDescriptor, presentation) + sizeof(DMUI_ChoiceDescriptor::presentation) == sizeof(DMUI_ChoiceDescriptor));
static_assert(offsetof(DMUI_ChoiceResult, completed) + sizeof(DMUI_ChoiceResult::completed) == sizeof(DMUI_ChoiceResult));
static_assert(offsetof(DMUI_ColorPreset, tooltip) + sizeof(DMUI_ColorPreset::tooltip) == sizeof(DMUI_ColorPreset));
static_assert(offsetof(DMUI_ColorEditDescriptor, flags) + sizeof(DMUI_ColorEditDescriptor::flags) == sizeof(DMUI_ColorEditDescriptor));
static_assert(offsetof(DMUI_ColorEditResult, completed) + sizeof(DMUI_ColorEditResult::completed) == sizeof(DMUI_ColorEditResult));
static_assert(offsetof(DMUI_KeyCaptureDescriptor, warning) + sizeof(DMUI_KeyCaptureDescriptor::warning) == sizeof(DMUI_KeyCaptureDescriptor));
static_assert(offsetof(DMUI_KeyCaptureResult, chord) + sizeof(DMUI_KeyCaptureResult::chord) == sizeof(DMUI_KeyCaptureResult));
static_assert(offsetof(DMUI_StringListDescriptor, addHint) + sizeof(DMUI_StringListDescriptor::addHint) == sizeof(DMUI_StringListDescriptor));
static_assert(offsetof(DMUI_StringListResult, added) + sizeof(DMUI_StringListResult::added) == sizeof(DMUI_StringListResult));
static_assert(offsetof(DMUI_ButtonDescriptor, tooltip) + sizeof(DMUI_ButtonDescriptor::tooltip) == sizeof(DMUI_ButtonDescriptor));
static_assert(offsetof(DMUI_SelectableOptions, structSize) + sizeof(DMUI_SelectableOptions::structSize) == sizeof(DMUI_SelectableOptions));
static_assert(offsetof(DMUI_ProgressBarOptions, overlayText) + sizeof(DMUI_ProgressBarOptions::overlayText) == sizeof(DMUI_ProgressBarOptions));
static_assert(offsetof(DMUI_SpinnerDescriptor, id) + sizeof(DMUI_SpinnerDescriptor::id) == sizeof(DMUI_SpinnerDescriptor));
static_assert(offsetof(DMUI_ImageDrawOptions, heightUnits) + sizeof(DMUI_ImageDrawOptions::heightUnits) == sizeof(DMUI_ImageDrawOptions));
static_assert(offsetof(DMUI_PlotReferenceLine, color) + sizeof(DMUI_PlotReferenceLine::color) == sizeof(DMUI_PlotReferenceLine));
static_assert(offsetof(DMUI_PlotDescriptor, tone) + sizeof(DMUI_PlotDescriptor::tone) == sizeof(DMUI_PlotDescriptor));
static_assert(offsetof(DMUI_ExternalOpenDescriptor, workingDirectory) + sizeof(DMUI_ExternalOpenDescriptor::workingDirectory) == sizeof(DMUI_ExternalOpenDescriptor));
static_assert(offsetof(DMUI_LinkDescriptor, external) + sizeof(DMUI_LinkDescriptor::external) == sizeof(DMUI_LinkDescriptor));
static_assert(offsetof(DMUI_FaqEntry, answer) + sizeof(DMUI_FaqEntry::answer) == sizeof(DMUI_FaqEntry));
static_assert(offsetof(DMUI_PanelDescriptor, id) + sizeof(DMUI_PanelDescriptor::id) == sizeof(DMUI_PanelDescriptor));
static_assert(offsetof(DMUI_LayoutDescriptor, cells) + sizeof(DMUI_LayoutDescriptor::cells) == sizeof(DMUI_LayoutDescriptor));
static_assert(offsetof(DMUI_TableColumn, cell) + sizeof(DMUI_TableColumn::cell) == sizeof(DMUI_TableColumn));
static_assert(offsetof(DMUI_TableDescriptor, columns) + sizeof(DMUI_TableDescriptor::columns) == sizeof(DMUI_TableDescriptor));
static_assert(offsetof(DMUI_TableResult, sortChanged) + sizeof(DMUI_TableResult::sortChanged) == sizeof(DMUI_TableResult));
static_assert(offsetof(DMUI_CellOptions, background) + sizeof(DMUI_CellOptions::background) == sizeof(DMUI_CellOptions));
static_assert(offsetof(DMUI_TooltipOptions, placement) + sizeof(DMUI_TooltipOptions::placement) == sizeof(DMUI_TooltipOptions));
static_assert(offsetof(DMUI_PopupDescriptor, placement) + sizeof(DMUI_PopupDescriptor::placement) == sizeof(DMUI_PopupDescriptor));
static_assert(offsetof(DMUI_HoverOptions, structSize) + sizeof(DMUI_HoverOptions::structSize) == sizeof(DMUI_HoverOptions));
static_assert(offsetof(DMUI_StyleMetrics, frameRounding) + sizeof(DMUI_StyleMetrics::frameRounding) == sizeof(DMUI_StyleMetrics));
static_assert(offsetof(DMUI_ThemeTokens, windowBackground) + sizeof(DMUI_ThemeTokens::windowBackground) == sizeof(DMUI_ThemeTokens));
static_assert(offsetof(DMUI_PointerState, wheel) + sizeof(DMUI_PointerState::wheel) == sizeof(DMUI_PointerState));
static_assert(offsetof(DMUI_TimeInfo, seconds) + sizeof(DMUI_TimeInfo::seconds) == sizeof(DMUI_TimeInfo));
static_assert(offsetof(DMUI_CanvasDescriptor, id) + sizeof(DMUI_CanvasDescriptor::id) == sizeof(DMUI_CanvasDescriptor));
static_assert(offsetof(DMUI_CanvasResult, pointer) + sizeof(DMUI_CanvasResult::pointer) == sizeof(DMUI_CanvasResult));
static_assert(offsetof(DMUI_ImGuiRequest, commit) + sizeof(DMUI_ImGuiRequest::commit) == sizeof(DMUI_ImGuiRequest));
static_assert(offsetof(DMUI_ImGuiAccess, allocatorUserData) + sizeof(DMUI_ImGuiAccess::allocatorUserData) == sizeof(DMUI_ImGuiAccess));
static_assert(offsetof(DMUI_DiagnosticDescriptor, detail) + sizeof(DMUI_DiagnosticDescriptor::detail) == sizeof(DMUI_DiagnosticDescriptor));
static_assert(offsetof(DMUI_NotificationDescriptor, title) + sizeof(DMUI_NotificationDescriptor::title) == sizeof(DMUI_NotificationDescriptor));
static_assert(offsetof(DMUI_DialogDescriptor, initialText) + sizeof(DMUI_DialogDescriptor::initialText) == sizeof(DMUI_DialogDescriptor));
static_assert(offsetof(DMUI_DialogEvent, submissionId) + sizeof(DMUI_DialogEvent::submissionId) == sizeof(DMUI_DialogEvent));
static_assert(offsetof(DMUI_ImageDescriptor, pixels) + sizeof(DMUI_ImageDescriptor::pixels) == sizeof(DMUI_ImageDescriptor));
static_assert(offsetof(DMUI_FileImageDescriptor, utf8Path) + sizeof(DMUI_FileImageDescriptor::utf8Path) == sizeof(DMUI_FileImageDescriptor));
static_assert(offsetof(DMUI_MemoryImageDescriptor, byteCount) + sizeof(DMUI_MemoryImageDescriptor::byteCount) == sizeof(DMUI_MemoryImageDescriptor));
static_assert(offsetof(DMUI_D3D11ImageDescriptor, shaderResourceView) + sizeof(DMUI_D3D11ImageDescriptor::shaderResourceView) == sizeof(DMUI_D3D11ImageDescriptor));
static_assert(offsetof(DMUI_ImageInfo, deviceGeneration) + sizeof(DMUI_ImageInfo::deviceGeneration) == sizeof(DMUI_ImageInfo));
static_assert(offsetof(DMUI_ManagedOverlayOptions, allowArrangement) + sizeof(DMUI_ManagedOverlayOptions::allowArrangement) == sizeof(DMUI_ManagedOverlayOptions));
static_assert(offsetof(DMUI_OverlayInfo, focusGeneration) + sizeof(DMUI_OverlayInfo::focusGeneration) == sizeof(DMUI_OverlayInfo));
static_assert(offsetof(DMUI_IconResolutionRequest, secondaryMetadata) + sizeof(DMUI_IconResolutionRequest::secondaryMetadata) == sizeof(DMUI_IconResolutionRequest));
