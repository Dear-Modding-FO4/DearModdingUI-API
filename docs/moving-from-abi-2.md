# Moving from ABI 2

A mod built with the ABI 2 kit keeps working on an ABI 3 host without a rebuild. Its pages keep the ABI 2 look. A mod moves when it is rebuilt with this kit, and its pages then need the changes below.

## What works differently

- The host draws rows, sections, and controls. Calls that set widths, positions, colors, or style variables are gone, and `ui::Layout` arranges cells.
- Settings are declared in `dmui::Fields` lists and edit a struct directly. Pages have no Apply or Revert, and a mod saves when an edit reports `completed`.
- A `Client` call returns its `Result`. `Client::LastResult()` is gone.
- Hotkeys and toolbar buttons are one thing, an action. A mod has one button in the title bar, and each page has its own. Action ids are dotted and unique across all mods.
- Action callbacks cannot draw.
- Frame demand is a switch. Calling it twice with `true` needs only one `false`.
- Overlay sizes are in units. `.measure = dmui::Measure::kPixels` keeps pixels.
- Times are in seconds, and colors are packed `0xRRGGBBAA`.
- The host translates a `$key` in labels, dialogs, notifications, and other text it shows, so most calls to `Localize` can go. [Translate text](getting-started.md#translate-text) lists the exceptions.

## Client calls

| ABI 2 | ABI 3 |
|---|---|
| `Client{ id, name, version, icon }` | `Client{ { .id, .name, .version, .icon } }` |
| `ClientOriginKind::kBridged` | Gone. Every mod is listed under Mods. |
| `AddSettingsPage`, `SettingsPage`, `SettingGroup`, `SettingDescriptor` | `dmui::Fields` with `AddPage` |
| `PageDescriptor`, `CategoryDescriptor` | `PageInfo`, `CategoryInfo`. `displayName` is `name`, `categoryId` is `category`, and `iconName` is `icon`. |
| `DMUI_PageHandle` | `dmui::Page` |
| `AddPage` with the overlay kind | `AddOverlay` |
| `ConfigureOverlay` | The options of `AddOverlay`. `ConfigureOverlay` still changes them later and takes `dmui::OverlayOptions`. |
| `BindSetting` | A struct member, or `dmui::Bind` |
| `AddHotkeyAction` | `AddAction` with `.chord` |
| `AddAction` for a toolbar button | `AddAction` with `.titleBar` or `.page` |
| `PostNotification` with milliseconds | `PostNotification` with `.durationSeconds` |
| `DMUI_STATUS_SEVERITY_SUCCESS` and the others | `dmui::Severity::kSuccess` |
| `QueryHotkeyBinding` | `ActionBinding` |
| `SetHotkeyActionEnabled` | `SetActionEnabled` |
| `UnregisterHotkeyAction` | `RemoveAction` |
| `RequestFrame`, `ReleaseFrame` | `SetFrameDemand` |
| `RequestOverlayFocus`, `ReleaseOverlayFocus` | `SetOverlayFocus` |
| `QueryOverlay`, `QueryOverlayFocus` | `OverlayInfo` |
| `LoadImageFile` | `CreateImageFromFile` |
| `ImportD3D11Image` | `CreateImageFromD3D11` |
| `QueryImage`, `UpdateImage` | `Image::Info`, `Image::Update` |
| `Client::Localize`, `LocalizeString` | `Client::Translate`. It takes no default text, so put that in `<client id>_en.txt`. |
| `Client::ResolveText` | `dmui::ResolveText` |
| `Client::ResolveIconGlyph` | `dmui::ResolveIconGlyph` |
| `RequestDialog`, `PollDialogEvent` | `dmui::DialogSession` |
| `QueryVideoMemory`, `AttachSwapChain` | None. Ask DXGI for video memory. |

## Drawing calls

| ABI 2 | ABI 3 |
|---|---|
| `Checkbox` | `ui::Toggle` |
| `SliderScalar`, `DragScalar`, `InputScalar` | `ui::Numeric` |
| `DrawChoice`, `BeginCombo` | `ui::Choice` |
| `ChoiceOption{ value, label, key, enabled }` | `ui::ChoiceOption{ value, label, tooltip, enabled }`. The key is gone, and the third member now shows as a tooltip. |
| `DrawSearchInput`, `InputText`, `InputTextEditor` | `ui::TextInput`. History, completion, and other key options are in `TextInput.h`. |
| `TextEditFlags::kReload` | `TextInputValue::Replace` |
| `FieldScope`, `SettingsTableScope`, `DrawLabeledValue` | `ui::Field` |
| `DrawSectionHeader`, `DrawCollapsingSectionHeader`, `CollapsingHeader` | `ui::Section` |
| `PanelScope`, `DisabledScope`, `TooltipScope`, `PopupScope` | `ui::Panel`, `ui::Disabled`, `ui::Tooltip`, `ui::Popup` |
| `ModalScope` | `dmui::DialogSession` |
| `BeginTooltipAt` | `ui::Tooltip` with `.placement` |
| `FontGuard` | `ui::Font` |
| `TextTone` | `ui::Tone` |
| `SameLine`, `SetNextItemWidth` | `ui::Layout` |
| `BeginTable`, `ListClipper` | `ui::Table` and its `Rows()` |
| `PushID` | `ui::Id` |
| `CalcTextSize` | `ui::MeasureText` |
| `Text`, `TextColored`, `TextDisabled`, `TextWrapped`, `TextUnformatted`, `DrawStyledText`, `DrawBulletText` | `ui::Text` |
| `DrawTextView` | `ui::TextView` with `dmui::TextLog` |
| `PlotLines`, `PlotAnnotated` | `ui::Plot` |
| `WindowDrawList` and the other draw lists, `Dummy` | `ui::Draw` and `ui::Canvas` |
| `GetThemeColors`, `GetStyleMetrics` | `ui::Theme`, `ui::Metrics` |

`ui::Selectable`, `ui::Separator`, and `ui::Spacing` keep their names. Rows and sections already have their own spacing.

`Presentation.h`, `Localization.h`, `IconGlyphs.h`, and `VisualDecisions.h` are gone. `Client.h` covers most mods, and `Draw.h`, `TextView.h`, and `ImGui.h` are included on their own.
