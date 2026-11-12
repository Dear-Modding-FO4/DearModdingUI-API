#pragma once

#include <DearModdingUI/Fields.h>
#include <DearModdingUI/UI.h>
#include <DearModdingUI/Win32Discovery.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <exception>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// The client: one per mod, a global. It finds the host, registers the mod, and
// carries the host calls. API.h holds each call's full contract.
//
//   inline dmui::Client g_client{ { .id = "weather", .name = "Weather Overhaul",
//       .version = { 1, 0 } } };
//
//   void Initialize()  // F4SE kPostPostLoad
//   {
//       if (!g_client.Connect())
//           return;
//       g_client.AddPage({ .id = "weather", .name = "Weather" }, DrawWeather, kWeatherFields);
//   }
//
// - Pages, categories, and observers are added before the game's first frame.
//   Actions are added and removed at any time.
// - An Add call the host refuses also shows on the host's diagnostics, so it is
//   seen even when its result is ignored.
// - Every other call returns its Result and reports nothing: results such as
//   BUSY are ordinary.
// - Any thread may call anything here unless its comment names a place.
// - What the client is given to run (a page function, a callback) may throw:
//   the exception becomes a diagnostic and never reaches the host.

namespace dmui
{
	class Client;

	struct Version
	{
		uint16_t major{};
		uint16_t minor{};
	};

	// What a host call answered: true when it succeeded.
	struct Result
	{
		constexpr Result() noexcept = default;
		constexpr Result(DMUI_Result a_code) noexcept :
			code(a_code) {}

		[[nodiscard]] constexpr explicit operator bool() const noexcept { return code == DMUI_RESULT_OK; }
		[[nodiscard]] constexpr bool operator==(DMUI_Result a_code) const noexcept { return code == a_code; }
		// The result's name, for a log.
		[[nodiscard]] const char* Name() const noexcept { return DMUI_ResultToString(code); }

		DMUI_Result code{ DMUI_RESULT_OK };
	};

	// Empty when the host refused to add it.
	struct Page
	{
		DMUI_PageHandle value{ DMUI_INVALID_PAGE_HANDLE };

		[[nodiscard]] constexpr explicit operator bool() const noexcept { return value != DMUI_INVALID_PAGE_HANDLE; }
		[[nodiscard]] constexpr bool operator==(const Page&) const noexcept = default;
	};

	// Empty when the host refused to add it.
	struct Action
	{
		DMUI_ActionHandle value{ DMUI_INVALID_ACTION_HANDLE };

		[[nodiscard]] constexpr explicit operator bool() const noexcept { return value != DMUI_INVALID_ACTION_HANDLE; }
		[[nodiscard]] constexpr bool operator==(const Action&) const noexcept = default;
	};

	// Strings are copied by the client's constructor.
	struct ClientInfo
	{
		// Unique across all mods, and the owner name of its translation files.
		CStr id;
		CStr name;
		Version version;
		CStr icon;
		// Required by AttachSwapChain.
		bool replacesRenderer{};
		// Set only by a bridge: names what it bridges.
		CStr bridgeSource;
		// The host runs exactly one of these, once, on the render thread.
		// Neither is a page function, so neither may draw.
		std::function<void()> onReady;
		std::function<void(DMUI_UnavailableReason)> onUnavailable;
	};

	struct CategoryInfo
	{
		CStr id;
		CStr name;
		CStr icon;
		int32_t sortKey{};
	};

	struct PageInfo
	{
		CStr id;
		CStr name;
		// The id of a category this client added; empty for none.
		CStr category;
		CStr summary;
		CStr icon;
		int32_t sortKey{};
	};

	// A chord that lets the player bind an action that has no default key.
	inline constexpr const char* kUnbound{ "none" };

	// When an action's chord may fire.
	enum class ActionContext : uint32_t
	{
		kAlways = DMUI_ACTION_CONTEXT_ALWAYS,
		// Only while the menu is closed and no overlay or dialog has focus.
		kHostInputInactive = DMUI_ACTION_CONTEXT_HOST_INPUT_INACTIVE,
		// As above, and only while the game has no menu of its own open.
		kGameplayUnobstructed = DMUI_ACTION_CONTEXT_GAMEPLAY_UNOBSTRUCTED
	};

	// One command a player can run from search, the toolbar, or a key.
	struct ActionInfo
	{
		// Dotted and unique across all mods ("mymod.reload"): saved bindings
		// key on it.
		CStr id;
		CStr name;
		CStr icon;
		CStr tooltip;
		// Shown as a button on the mod's toolbar.
		bool toolbar{};
		// A default chord such as "Ctrl+F5", or kUnbound, lets the player bind
		// it. Empty leaves it to search and the toolbar.
		CStr chord;
		ActionContext context{ ActionContext::kAlways };
		int32_t sortKey{};
	};

	struct ActionEvent
	{
		// False is a key's release. A toolbar button sends only a press.
		bool pressed{};
		bool fromKey{};
		Action action;
	};

	enum class PageActivityKind : uint32_t
	{
		kActivated = DMUI_PAGE_ACTIVITY_ACTIVATED,
		kChanged = DMUI_PAGE_ACTIVITY_CHANGED,
		kDeactivated = DMUI_PAGE_ACTIVITY_DEACTIVATED
	};

	// A change into, out of, or between this client's own pages.
	struct PageActivity
	{
		PageActivityKind kind{ PageActivityKind::kActivated };
		Page previous;
		Page active;
	};

	// A toast. A repeat of the newest one is counted on it.
	struct Notification
	{
		CStr message;
		CStr title;
		Severity severity{ Severity::kInfo };
		// Zero is the host's default.
		uint32_t durationMilliseconds{};
	};

	// A lasting report on the host's diagnostics; a repeat is counted on it.
	struct Diagnostic
	{
		CStr summary;
		CStr detail;
		// What it is about, such as a file or a page.
		CStr scope;
		Severity severity{ Severity::kWarning };
	};

	enum class Anchor : uint32_t
	{
		kTopLeft = DMUI_OVERLAY_ANCHOR_TOP_LEFT,
		kTopRight = DMUI_OVERLAY_ANCHOR_TOP_RIGHT,
		kBottomLeft = DMUI_OVERLAY_ANCHOR_BOTTOM_LEFT,
		kBottomRight = DMUI_OVERLAY_ANCHOR_BOTTOM_RIGHT,
		// offset is the window's top-left, scaled by the UI scale.
		kFree = DMUI_OVERLAY_ANCHOR_FREE,
		// offset is the window's top-left in unscaled screen pixels.
		kScreenPosition = DMUI_OVERLAY_ANCHOR_SCREEN_POSITION
	};

	// An overlay's default placement, in screen pixels. What the player
	// arranged and saved wins until ResetOverlay.
	struct OverlayOptions
	{
		Anchor anchor{ Anchor::kTopLeft };
		// Inset from the anchored corner.
		ui::Vec2 offset{};
		// Zero uses minimumSize, or fits the content.
		ui::Vec2 size{};
		ui::Vec2 minimumSize{};
		// Zero on an axis is no maximum.
		ui::Vec2 maximumSize{};
		float opacity{ 1.0f };
		// 0.5 to 3.
		float contentScale{ 1.0f };
		bool background{ true };
		bool border{ true };
		// The player may move and resize it while it has focus.
		bool allowArrangement{};
	};

	// Uncompressed pixels: RGBA, 8 bits each, straight alpha.
	struct Pixels
	{
		uint32_t width{};
		uint32_t height{};
		const void* data{};
		// How many bytes at data may be read.
		size_t byteCount{};
		// Bytes from one row to the next; zero is width * 4.
		size_t rowPitch{};
	};

	struct DialogInfo
	{
		CStr title;
		CStr body;
		// Both labels are required.
		CStr acceptLabel;
		CStr cancelLabel;
		// Zero asks to confirm. Otherwise the player types text of at most
		// this many bytes, terminator included; the most is 4096.
		uint32_t textBytes{};
		CStr hint;
		CStr initialText;
	};

	namespace detail
	{
		[[nodiscard]] inline std::string Owned(CStr a_text) { return a_text.c_str() ? a_text.c_str() : ""; }

		// Null for none, which is how the host tells "not given" apart.
		[[nodiscard]] inline const char* OrNull(const std::string& a_text) noexcept
		{
			return a_text.empty() ? nullptr : a_text.c_str();
		}

		[[nodiscard]] inline DMUI_ImageDescriptor Native(const Pixels& a_pixels) noexcept
		{
			auto native = Sized<DMUI_ImageDescriptor>();
			native.width = a_pixels.width;
			native.height = a_pixels.height;
			native.pixelFormat = DMUI_PIXEL_FORMAT_RGBA8_UNORM;
			native.rowPitch = a_pixels.rowPitch != 0 ? a_pixels.rowPitch : size_t{ a_pixels.width } * 4;
			native.accessibleByteCount = a_pixels.byteCount;
			native.pixels = a_pixels.data;
			return native;
		}
	}

	// An image the host holds for this mod, released when this goes away. Pass
	// it to ui::Image or a shape list. Empty when the host refused to make it;
	// Info() then says why.
	class Image
	{
	public:
		Image() noexcept = default;
		~Image() noexcept { Release(); }

		Image(const Image&) = delete;
		Image& operator=(const Image&) = delete;

		Image(Image&& a_other) noexcept :
			m_api(a_other.m_api),
			m_client(a_other.m_client),
			m_handle(std::exchange(a_other.m_handle, DMUI_INVALID_IMAGE_HANDLE)),
			m_failure(a_other.m_failure)
		{}

		Image& operator=(Image&& a_other) noexcept
		{
			if (this != std::addressof(a_other))
			{
				Release();
				m_api = a_other.m_api;
				m_client = a_other.m_client;
				m_handle = std::exchange(a_other.m_handle, DMUI_INVALID_IMAGE_HANDLE);
				m_failure = a_other.m_failure;
			}
			return *this;
		}

		[[nodiscard]] explicit operator bool() const noexcept { return m_handle != DMUI_INVALID_IMAGE_HANDLE; }
		[[nodiscard]] operator ImageHandle() const noexcept { return { m_handle }; }

		// A file or memory image is LOADING until decoded, then READY or
		// FAILED with the reason in failure.
		[[nodiscard]] DMUI_ImageInfo Info() const noexcept
		{
			auto info = detail::Sized<DMUI_ImageInfo>();
			auto result = m_failure;
			if (*this)
				result = m_api->getImageInfo(m_client, m_handle, &info);
			else if (result == DMUI_RESULT_OK)
				info.status = DMUI_IMAGE_STATUS_RELEASED;
			if (result != DMUI_RESULT_OK)
			{
				info.status = DMUI_IMAGE_STATUS_FAILED;
				info.failure = result;
			}
			return info;
		}

		// Replaces the whole image, and its size may change. Only for an image
		// made from Pixels, and only from a page function or another host
		// callback.
		Result Update(const Pixels& a_pixels) noexcept
		{
			if (!*this)
				return DMUI_RESULT_STALE_HANDLE;
			const auto native = detail::Native(a_pixels);
			return m_api->updateImage(m_client, m_handle, &native);
		}

		void Release() noexcept
		{
			if (*this)
				m_api->releaseImage(m_client, std::exchange(m_handle, DMUI_INVALID_IMAGE_HANDLE));
		}

	private:
		friend class Client;

		const DMUI_HostAPI* m_api{};
		DMUI_ClientHandle m_client{ DMUI_INVALID_CLIENT_HANDLE };
		DMUI_ImageHandle m_handle{ DMUI_INVALID_IMAGE_HANDLE };
		DMUI_Result m_failure{ DMUI_RESULT_OK };
	};

	// It lives as long as the plugin: the host keeps what it registered until
	// the game exits.
	class Client
	{
	public:
		using GetAPI = const DMUI_HostAPI* (DMUI_CALL*)(uint32_t) noexcept;

		explicit Client(ClientInfo a_info) :
			m_id(detail::Owned(a_info.id)),
			m_name(detail::Owned(a_info.name)),
			m_icon(detail::Owned(a_info.icon)),
			m_bridgeSource(detail::Owned(a_info.bridgeSource)),
			m_version(a_info.version),
			m_replacesRenderer(a_info.replacesRenderer),
			m_onReady(std::move(a_info.onReady)),
			m_onUnavailable(std::move(a_info.onUnavailable))
		{}

		Client(const Client&) = delete;
		Client& operator=(const Client&) = delete;

		// Call once, from F4SE's kPostPostLoad or later, before the game's
		// first frame. HOST_NOT_INITIALIZED when the host is not installed, and
		// UNSUPPORTED_ABI when it is older than this kit. Until it succeeds
		// every other call fails with CLIENT_NOT_FOUND.
		[[nodiscard]] Result Connect()
		{
			return Connect(detail::ResolveHostSymbol<GetAPI>("DMUI_GetAPI"));
		}

		// For a host that is not the installed DLL, such as a preview build.
		[[nodiscard]] Result Connect(GetAPI a_getAPI)
		{
			if (Connected())
				return DMUI_RESULT_OK;
			if (!a_getAPI)
				return DMUI_RESULT_HOST_NOT_INITIALIZED;
			uint32_t minor{};
			const auto* const api = detail::NegotiateAPI(a_getAPI, minor);
			if (!api || api->abiMajor != DMUI_ABI_MAJOR || !api->ui)
				return DMUI_RESULT_UNSUPPORTED_ABI;

			auto descriptor = detail::Sized<DMUI_ClientDescriptor>();
			descriptor.version = DMUI_MAKE_VERSION(m_version.major, m_version.minor);
			descriptor.id = m_id.c_str();
			descriptor.displayName = m_name.c_str();
			descriptor.onHostReady = &OnHostReady;
			descriptor.onHostUnavailable = &OnHostUnavailable;
			descriptor.userData = this;
			descriptor.icon = detail::OrNull(m_icon);
			descriptor.bridgeSourceLabel = detail::OrNull(m_bridgeSource);
			descriptor.capabilities = m_replacesRenderer ? DMUI_CLIENT_CAPABILITY_RENDERER_REPLACEMENT : DMUI_CLIENT_CAPABILITY_NONE;
			descriptor.origin = m_bridgeSource.empty() ? DMUI_CLIENT_ORIGIN_NATIVE : DMUI_CLIENT_ORIGIN_BRIDGED;

			// Set first: a callback may run before registerClient returns.
			m_api = api;
			m_minor = minor;
			DMUI_ClientHandle handle{ DMUI_INVALID_CLIENT_HANDLE };
			if (const auto result = api->registerClient(&descriptor, &handle); result != DMUI_RESULT_OK)
			{
				m_api = nullptr;
				return result;
			}
			m_handle = handle;

			// Frees the callbacks of removed actions; see RemoveAction.
			auto observer = detail::Sized<DMUI_FrameObserverDescriptor>();
			observer.callback = &OnSweepFrame;
			observer.userData = this;
			DMUI_FrameObserverHandle unused{};
			Reported("Connect", m_id, Call<&DMUI_HostAPI::registerFrameObserver>(&observer, &unused));
			return DMUI_RESULT_OK;
		}

		[[nodiscard]] bool Connected() const noexcept { return m_handle != DMUI_INVALID_CLIENT_HANDLE; }
		// The host's minor of this major; zero until connected.
		[[nodiscard]] uint32_t AbiMinor() const noexcept { return m_minor; }

		// ---- Pages ----

		Result AddCategory(const CategoryInfo& a_info)
		{
			auto native = detail::Sized<DMUI_CategoryDescriptor>();
			native.sortKey = a_info.sortKey;
			native.id = a_info.id.c_str();
			native.displayName = a_info.name.c_str();
			native.icon = a_info.icon.c_str();
			return Reported("AddCategory", a_info.id, Call<&DMUI_HostAPI::registerCategory>(&native));
		}

		// A page in the menu. a_draw is the page function: the only place the
		// ui:: calls work. Each list given is declared to the host, so search
		// finds its fields before the page was ever opened; a list must outlive
		// the client.
		template <class... Lists>
		Page AddPage(const PageInfo& a_info, std::function<void()> a_draw, const Fields<Lists>&... a_fields)
		{
			const auto* const page = RegisterPage(DMUI_PAGE_KIND_SETTINGS, "AddPage", a_info, std::move(a_draw));
			if (!page)
				return {};
			if constexpr (sizeof...(Lists) > 0)
			{
				const std::scoped_lock lock{ m_mutex };
				(m_fieldLists.emplace_back([&a_fields, id = page->id.c_str()](std::vector<DMUI_FieldDeclaration>& a_declarations) {
					detail::FieldsAccess::Declare(a_fields, id, a_declarations);
				}), ...);
				// The host's call replaces the whole list, so every page's go.
				std::vector<DMUI_FieldDeclaration> declarations;
				for (const auto& list : m_fieldLists)
					list(declarations);
				Reported("AddPage fields", a_info.id,
					Call<&DMUI_HostAPI::declareFields>(declarations.data(), static_cast<uint32_t>(declarations.size())));
			}
			return { page->handle };
		}

		// A window over the game. It draws only while SetFrameDemand is on, and
		// takes the keyboard and mouse only while SetOverlayFocus is on.
		Page AddOverlay(const PageInfo& a_info, std::function<void()> a_draw, const OverlayOptions& a_options = {})
		{
			const auto* const page = RegisterPage(DMUI_PAGE_KIND_OVERLAY, "AddOverlay", a_info, std::move(a_draw));
			if (!page)
				return {};
			Reported("AddOverlay", a_info.id, ConfigureOverlay({ page->handle }, a_options).code);
			return { page->handle };
		}

		// Opens the menu on one of this client's pages, on the next frame.
		Result SelectPage(Page a_page) noexcept { return Call<&DMUI_HostAPI::selectPage>(a_page.value); }

		// Opens the page and the sections around the row, scrolls to it, and
		// highlights it. a_fieldId is a declared field's id or a ui::Field's.
		Result RevealField(Page a_page, CStr a_fieldId) noexcept
		{
			return Call<&DMUI_HostAPI::revealField>(a_page.value, a_fieldId.c_str());
		}

		// ---- Overlays ----

		Result ConfigureOverlay(Page a_page, const OverlayOptions& a_options) noexcept
		{
			auto native = detail::Sized<DMUI_ManagedOverlayOptions>();
			native.anchor = static_cast<DMUI_OverlayAnchor>(a_options.anchor);
			native.offset = a_options.offset;
			native.size = a_options.size;
			native.minimumSize = a_options.minimumSize;
			native.maximumSize = a_options.maximumSize;
			native.opacity = a_options.opacity;
			native.contentScale = a_options.contentScale;
			native.backgroundVisible = a_options.background;
			native.borderVisible = a_options.border;
			native.allowArrangement = a_options.allowArrangement;
			return Call<&DMUI_HostAPI::configureOverlay>(a_page.value, &native);
		}

		// Forgets the placement the player saved.
		Result ResetOverlay(Page a_page) noexcept { return Call<&DMUI_HostAPI::resetOverlay>(a_page.value); }

		// On: the overlay draws every frame, menu open or closed. Off also ends
		// its focus.
		Result SetFrameDemand(Page a_overlay, bool a_demanded) noexcept
		{
			return Call<&DMUI_HostAPI::setFrameDemand>(a_overlay.value, a_demanded ? 1u : 0u);
		}

		// Takes effect on the next frame. BUSY while the menu is open or
		// another overlay has focus; NO_FRAME_DEMAND without SetFrameDemand.
		Result SetOverlayFocus(Page a_overlay, bool a_focused) noexcept
		{
			return Call<&DMUI_HostAPI::setOverlayFocus>(a_overlay.value, a_focused ? 1u : 0u);
		}

		// Where the overlay is, whether it has focus, and why focus last ended.
		// All zero when the host has no answer.
		[[nodiscard]] DMUI_OverlayInfo OverlayInfo(Page a_overlay) const noexcept
		{
			auto info = detail::Sized<DMUI_OverlayInfo>();
			Call<&DMUI_HostAPI::getOverlayInfo>(a_overlay.value, &info);
			return info;
		}

		// ---- Actions ----

		// a_callback runs on the render thread and must not draw.
		Action AddAction(const ActionInfo& a_info, std::function<void(const ActionEvent&)> a_callback)
		{
			if (!a_callback)
			{
				Reported("AddAction", a_info.id, DMUI_RESULT_INVALID_ARGUMENT);
				return {};
			}
			auto state = std::make_unique<ActionState>(this, detail::Owned(a_info.id), std::move(a_callback));

			auto native = detail::Sized<DMUI_ActionDescriptor>();
			native.flags =
				(a_info.toolbar ? DMUI_ACTION_TOOLBAR : 0u) |
				(a_info.chord.empty() ? 0u : DMUI_ACTION_BINDABLE);
			native.id = a_info.id.c_str();
			native.displayName = a_info.name.c_str();
			native.icon = a_info.icon.c_str();
			native.tooltip = a_info.tooltip.c_str();
			native.suggestedChord = a_info.chord.c_str();
			native.callback = &OnAction;
			native.userData = state.get();
			native.sortKey = a_info.sortKey;
			native.contextPolicy = static_cast<DMUI_ActionContextPolicy>(a_info.context);

			const std::scoped_lock lock{ m_mutex };
			if (Reported("AddAction", a_info.id, Call<&DMUI_HostAPI::registerAction>(&native, &state->handle)) != DMUI_RESULT_OK)
				return {};
			return { m_actions.emplace_back(std::move(state))->handle };
		}

		// The action's own callback may call this. The player's saved binding
		// is kept and applies again when the id is added again.
		Result RemoveAction(Action a_action)
		{
			const std::scoped_lock lock{ m_mutex };
			const auto found = std::ranges::find(m_actions, a_action.value, [](const auto& a_state) { return a_state->handle; });
			if (found == m_actions.end())
				return DMUI_RESULT_ACTION_NOT_FOUND;
			if (const auto result = Call<&DMUI_HostAPI::unregisterAction>(a_action.value); result != DMUI_RESULT_OK)
				return result;
			// Its callback may still be running, so a later frame frees it.
			m_retired.push_back(std::move(*found));
			m_actions.erase(found);
			return DMUI_RESULT_OK;
		}

		// Disabling stops new presses; a toolbar button stays, greyed.
		Result SetActionEnabled(Action a_action, bool a_enabled) noexcept
		{
			return Call<&DMUI_HostAPI::setActionEnabled>(a_action.value, a_enabled ? 1u : 0u);
		}

		// The player's keyboard and mouse binding; chord is empty unless state
		// is DMUI_ACTION_BINDING_BOUND.
		[[nodiscard]] DMUI_ActionBindingInfo ActionBinding(Action a_action) const noexcept
		{
			auto binding = detail::Sized<DMUI_ActionBindingInfo>();
			binding.state = DMUI_ACTION_BINDING_UNBOUND_NEVER_SET;
			Call<&DMUI_HostAPI::getActionBinding>(a_action.value, &binding);
			return binding;
		}

		// ---- Observers ----

		// After each presented frame, on the render thread. It must not draw,
		// and it cannot be removed.
		Result AddFrameObserver(std::function<void()> a_callback)
		{
			const std::scoped_lock lock{ m_mutex };
			auto& observer = m_frameObservers.emplace_back(this, std::move(a_callback));
			auto native = detail::Sized<DMUI_FrameObserverDescriptor>();
			native.callback = &OnFrame;
			native.userData = &observer;
			DMUI_FrameObserverHandle unused{};
			const auto result = observer.run ? Call<&DMUI_HostAPI::registerFrameObserver>(&native, &unused) : DMUI_RESULT_INVALID_ARGUMENT;
			if (result != DMUI_RESULT_OK)
				m_frameObservers.pop_back();
			return Reported("AddFrameObserver", m_id, result);
		}

		// It cannot be removed.
		Result AddPageActivityObserver(std::function<void(const PageActivity&)> a_callback)
		{
			const std::scoped_lock lock{ m_mutex };
			auto& observer = m_pageObservers.emplace_back(this, std::move(a_callback));
			auto native = detail::Sized<DMUI_PageActivityObserverDescriptor>();
			native.callback = &OnPageActivity;
			native.userData = &observer;
			DMUI_PageActivityObserverHandle unused{};
			const auto result = observer.run ? Call<&DMUI_HostAPI::registerPageActivityObserver>(&native, &unused) : DMUI_RESULT_INVALID_ARGUMENT;
			if (result != DMUI_RESULT_OK)
				m_pageObservers.pop_back();
			return Reported("AddPageActivityObserver", m_id, result);
		}

		// ---- Telling the user ----

		// Replaces the mod's status line. Warnings and errors stay until
		// dismissed; the rest clear after a few seconds.
		Result SetStatus(Severity a_severity, CStr a_message) noexcept
		{
			return Call<&DMUI_HostAPI::setStatus>(static_cast<DMUI_Severity>(a_severity), a_message.c_str());
		}

		Result PostNotification(const Notification& a_notification) noexcept
		{
			auto native = detail::Sized<DMUI_NotificationDescriptor>();
			native.severity = static_cast<DMUI_Severity>(a_notification.severity);
			native.durationMilliseconds = a_notification.durationMilliseconds;
			native.message = a_notification.message.c_str();
			native.title = a_notification.title.c_str();
			return Call<&DMUI_HostAPI::postNotification>(&native);
		}

		// Past 16 different reports the host drops new ones.
		Result ReportDiagnostic(const Diagnostic& a_diagnostic) const noexcept
		{
			auto native = detail::Sized<DMUI_DiagnosticDescriptor>();
			native.severity = static_cast<DMUI_Severity>(a_diagnostic.severity);
			native.scope = a_diagnostic.scope.c_str();
			native.summary = a_diagnostic.summary.c_str();
			native.detail = a_diagnostic.detail.c_str();
			return Call<&DMUI_HostAPI::reportDiagnostic>(&native);
		}

		// ---- Images ----

		// From a page function or another host callback, once the host is ready.
		[[nodiscard]] Image CreateImage(const Pixels& a_pixels) noexcept
		{
			const auto native = detail::Native(a_pixels);
			return MakeImage(DMUI_IMAGE_KIND_PIXELS, &native);
		}

		// Decoded in the background. A relative path is under the game's Data
		// folder. DDS, PNG, JPEG, BMP, GIF, or TIFF.
		[[nodiscard]] Image CreateImageFromFile(CStr a_utf8Path) noexcept
		{
			auto native = detail::Sized<DMUI_FileImageDescriptor>();
			native.utf8Path = a_utf8Path.c_str();
			return MakeImage(DMUI_IMAGE_KIND_FILE, &native);
		}

		// An encoded image file held in memory; copied before this returns and
		// decoded in the background.
		[[nodiscard]] Image CreateImageFromMemory(std::span<const std::byte> a_encoded) noexcept
		{
			auto native = detail::Sized<DMUI_MemoryImageDescriptor>();
			native.bytes = a_encoded.data();
			native.byteCount = a_encoded.size();
			return MakeImage(DMUI_IMAGE_KIND_MEMORY, &native);
		}

		// A live ID3D11ShaderResourceView on the game's device; the host takes
		// its own reference. From a host callback, once the host is ready. A
		// zero content size is the view's own.
		[[nodiscard]] Image CreateImageFromD3D11(void* a_shaderResourceView, uint32_t a_contentWidth = 0, uint32_t a_contentHeight = 0) noexcept
		{
			auto native = detail::Sized<DMUI_D3D11ImageDescriptor>();
			native.contentWidth = a_contentWidth;
			native.contentHeight = a_contentHeight;
			native.shaderResourceView = a_shaderResourceView;
			return MakeImage(DMUI_IMAGE_KIND_D3D11_VIEW, &native);
		}

		// ---- Services ----

		// state is READY once pages can draw; menuVisible is the menu.
		[[nodiscard]] DMUI_HostStateInfo State() const noexcept
		{
			auto state = detail::Sized<DMUI_HostStateInfo>();
			Host<&DMUI_HostAPI::getState>(&state);
			return state;
		}

		// A translation from Interface\Translations\<owner>_<language>.txt,
		// for text the mod builds itself; the host already translates a whole
		// "$key" it is given to draw. An empty owner is this client's id. It
		// may read the file, so keep the answer.
		[[nodiscard]] std::optional<std::string> ResolveText(CStr a_key, CStr a_owner = {}) const
		{
			const auto* const owner = a_owner.empty() ? m_id.c_str() : a_owner.c_str();
			std::string text(64, '\0');
			uint32_t required{};
			auto result = Host<&DMUI_HostAPI::resolveText>(owner, a_key.c_str(), text.data(), static_cast<uint32_t>(text.size()), &required);
			if (result == DMUI_RESULT_BUFFER_TOO_SMALL)
			{
				text.resize(required);
				result = Host<&DMUI_HostAPI::resolveText>(owner, a_key.c_str(), text.data(), required, &required);
			}
			if (result != DMUI_RESULT_OK || required == 0)
				return std::nullopt;
			text.resize(required - 1);
			return text;
		}

		// An icon's code point in the host's icon font, for a mod that puts one
		// in its own text or drawing. a_title is text to pick an icon from when
		// a_name is empty or unknown. Empty when nothing matched.
		[[nodiscard]] std::optional<char32_t> ResolveIconGlyph(CStr a_name, CStr a_title = {}) const noexcept
		{
			auto request = detail::Sized<DMUI_IconResolutionRequest>();
			request.explicitName = a_name.c_str();
			request.primaryMetadata = a_title.c_str();
			uint32_t glyph{};
			if (Host<&DMUI_HostAPI::resolveIconGlyph>(&request, &glyph) != DMUI_RESULT_OK || glyph == 0)
				return std::nullopt;
			return static_cast<char32_t>(glyph);
		}

		// Starts opening a link, file, or folder. It runs on the caller's
		// thread and may touch the disk. On EXTERNAL_OPEN_FAILED a_nativeError
		// holds the Win32 error.
		Result OpenExternal(const ExternalOpen& a_open, uint32_t* a_nativeError = nullptr) noexcept
		{
			const auto native = detail::Native(a_open);
			return Call<&DMUI_HostAPI::openExternal>(&native, a_nativeError);
		}

		// Points the host at a swap chain this mod created. Needs
		// ClientInfo::replacesRenderer.
		Result AttachSwapChain(void* a_nativeSwapChain) noexcept
		{
			return Call<&DMUI_HostAPI::attachSwapChain>(a_nativeSwapChain);
		}

	private:
		friend class DialogSession;

		struct PageState
		{
			Client* owner{};
			std::string id;
			std::function<void()> draw;
			DMUI_PageHandle handle{ DMUI_INVALID_PAGE_HANDLE };
		};

		struct ActionState
		{
			Client* owner{};
			std::string id;
			std::function<void(const ActionEvent&)> run;
			DMUI_ActionHandle handle{ DMUI_INVALID_ACTION_HANDLE };
		};

		template <class Signature>
		struct Observer
		{
			Client* owner{};
			std::function<Signature> run;
		};

		// A call on this client; the slot's first argument is its handle.
		template <auto Slot, class... Arguments>
		DMUI_Result Call(Arguments... a_arguments) const noexcept
		{
			if (!Connected())
				return DMUI_RESULT_CLIENT_NOT_FOUND;
			if (m_minor < detail::SlotAbiMinor<Slot>)
				return DMUI_RESULT_UNSUPPORTED_ABI;
			return (m_api->*Slot)(m_handle, a_arguments...);
		}

		// A call that needs no client.
		template <auto Slot, class... Arguments>
		DMUI_Result Host(Arguments... a_arguments) const noexcept
		{
			if (!m_api)
				return DMUI_RESULT_HOST_NOT_INITIALIZED;
			if (m_minor < detail::SlotAbiMinor<Slot>)
				return DMUI_RESULT_UNSUPPORTED_ABI;
			return (m_api->*Slot)(a_arguments...);
		}

		void Diagnose(CStr a_scope, CStr a_summary, CStr a_detail = {}) const noexcept
		{
			ReportDiagnostic({ .summary = a_summary, .detail = a_detail, .scope = a_scope, .severity = Severity::kError });
		}

		// A refused Add goes on the host's diagnostics, under what was added.
		DMUI_Result Reported(const char* a_call, CStr a_id, DMUI_Result a_result) const noexcept
		{
			if (a_result == DMUI_RESULT_OK)
				return a_result;
			try
			{
				Diagnose(a_id, std::string{ a_call } + " failed: " + DMUI_ResultToString(a_result));
			}
			catch (...)
			{}
			return a_result;
		}

		// Runs what the mod gave the client. False when it threw.
		template <class Function>
		bool Guarded(CStr a_scope, const char* a_summary, Function&& a_function) const noexcept
		{
			try
			{
				a_function();
				return true;
			}
			catch (const std::exception& exception)
			{
				Diagnose(a_scope, a_summary, exception.what());
			}
			catch (...)
			{
				Diagnose(a_scope, a_summary);
			}
			return false;
		}

		// Null when the host refused.
		const PageState* RegisterPage(DMUI_PageKind a_kind, const char* a_call, const PageInfo& a_info, std::function<void()> a_draw)
		{
			if (!a_draw)
			{
				Reported(a_call, a_info.id, DMUI_RESULT_INVALID_ARGUMENT);
				return nullptr;
			}
			const std::scoped_lock lock{ m_mutex };
			auto& page = m_pages.emplace_back(this, detail::Owned(a_info.id), std::move(a_draw));

			auto native = detail::Sized<DMUI_PageDescriptor>();
			native.kind = a_kind;
			native.sortKey = a_info.sortKey;
			native.id = a_info.id.c_str();
			native.displayName = a_info.name.c_str();
			native.categoryId = a_info.category.c_str();
			native.summary = a_info.summary.c_str();
			native.icon = a_info.icon.c_str();
			native.draw = &OnDrawPage;
			native.userData = &page;
			if (Reported(a_call, a_info.id, Call<&DMUI_HostAPI::registerPage>(&native, &page.handle)) != DMUI_RESULT_OK)
			{
				m_pages.pop_back();
				return nullptr;
			}
			return &page;
		}

		[[nodiscard]] Image MakeImage(DMUI_ImageKind a_kind, const void* a_descriptor) const noexcept
		{
			Image image;
			image.m_api = m_api;
			image.m_client = m_handle;
			image.m_failure = Call<&DMUI_HostAPI::createImage>(a_kind, a_descriptor, &image.m_handle);
			return image;
		}

		static void DMUI_CALL OnHostReady(const DMUI_HostReadyInfo*, void* a_userData) noexcept
		{
			const auto& client = *static_cast<Client*>(a_userData);
			if (client.m_onReady)
				client.Guarded(client.m_id, "onReady threw", client.m_onReady);
		}

		static void DMUI_CALL OnHostUnavailable(DMUI_UnavailableReason a_reason, void* a_userData) noexcept
		{
			const auto& client = *static_cast<Client*>(a_userData);
			if (client.m_onUnavailable)
				client.Guarded(client.m_id, "onUnavailable threw", [&] { client.m_onUnavailable(a_reason); });
		}

		static DMUI_Result DMUI_CALL OnDrawPage(void* a_userData) noexcept
		{
			const auto& page = *static_cast<PageState*>(a_userData);
			const auto& client = *page.owner;
			// Outside the try: scopes still open when a page throws end here.
			const ui::detail::ScopedContext context{ client.m_api->ui, client.m_handle, client.m_minor };
			if (!client.Guarded(page.id, "The page function threw, so the page is disabled", page.draw))
				return DMUI_RESULT_CALLBACK_FAILED;
			if (context.Result() != DMUI_RESULT_OK)
				client.Guarded(page.id, "The page could not be reported", [&] {
					const auto summary = std::string{ context.FailedCall() } + " returned " +
						DMUI_ResultToString(context.Result()) + ", so the page is disabled";
					const auto detail = context.FailedId() ? std::string{ "id: " } + context.FailedId() : std::string{};
					client.Diagnose(page.id, summary, detail);
				});
			return context.Result();
		}

		// Any result but OK has the host quarantine the action.
		static DMUI_Result DMUI_CALL OnAction(const DMUI_ActionEvent* a_event, void* a_userData) noexcept
		{
			const auto& state = *static_cast<ActionState*>(a_userData);
			const auto pressed = a_event->kind == DMUI_ACTION_EVENT_PRESSED;
			// A kind from a later minor is not this callback's.
			if (!pressed && a_event->kind != DMUI_ACTION_EVENT_RELEASED)
				return DMUI_RESULT_OK;
			const ActionEvent event{ pressed, a_event->source == DMUI_ACTION_SOURCE_KEY, { a_event->action } };
			return state.owner->Guarded(state.id, "The action's callback threw, so the action is disabled", [&] { state.run(event); }) ?
				DMUI_RESULT_OK : DMUI_RESULT_CALLBACK_FAILED;
		}

		static void DMUI_CALL OnFrame(void* a_userData) noexcept
		{
			const auto& observer = *static_cast<Observer<void()>*>(a_userData);
			observer.owner->Guarded(observer.owner->m_id, "A frame observer threw", observer.run);
		}

		static void DMUI_CALL OnPageActivity(const DMUI_PageActivityInfo* a_info, void* a_userData) noexcept
		{
			const auto& observer = *static_cast<Observer<void(const PageActivity&)>*>(a_userData);
			const PageActivity activity{ static_cast<PageActivityKind>(a_info->kind), { a_info->previousPage }, { a_info->activePage } };
			observer.owner->Guarded(observer.owner->m_id, "A page activity observer threw", [&] { observer.run(activity); });
		}

		// Runs after any callback a removed action still had in flight.
		static void DMUI_CALL OnSweepFrame(void* a_userData) noexcept
		{
			auto& client = *static_cast<Client*>(a_userData);
			std::vector<std::unique_ptr<ActionState>> retired;
			{
				const std::scoped_lock lock{ client.m_mutex };
				retired.swap(client.m_retired);
			}
		}

		std::string m_id;
		std::string m_name;
		std::string m_icon;
		std::string m_bridgeSource;
		Version m_version;
		bool m_replacesRenderer{};
		std::function<void()> m_onReady;
		std::function<void(DMUI_UnavailableReason)> m_onUnavailable;

		const DMUI_HostAPI* m_api{};
		uint32_t m_minor{};
		DMUI_ClientHandle m_handle{ DMUI_INVALID_CLIENT_HANDLE };

		// Guards the lists below; never held while the mod's code runs.
		mutable std::mutex m_mutex;
		// Deques: the host holds a pointer to each element.
		std::deque<PageState> m_pages;
		std::deque<Observer<void()>> m_frameObservers;
		std::deque<Observer<void(const PageActivity&)>> m_pageObservers;
		std::vector<std::function<void(std::vector<DMUI_FieldDeclaration>&)>> m_fieldLists;
		std::vector<std::unique_ptr<ActionState>> m_actions;
		std::vector<std::unique_ptr<ActionState>> m_retired;
	};

	// One host dialog, owned by whoever opens it: a confirmation, or a line of
	// text to type. Call Open and Poll from a page function or a frame
	// observer, while the menu is open.
	//
	//   if (ui::Button({ .label = "Delete preset" }))
	//       g_confirm.Open(g_client, { .title = "Delete this preset?",
	//           .acceptLabel = "Delete", .cancelLabel = "Keep" },
	//           [](std::string_view) { DeletePreset(); return std::nullopt; });
	//   g_confirm.Poll();
	class DialogSession
	{
	public:
		// Given what the player typed, empty for a confirmation. Return an
		// error to show and keep the dialog open, or nothing to close it.
		using Submit = std::function<std::optional<std::string>(std::string_view)>;

		DialogSession() = default;
		~DialogSession() noexcept { Cancel(); }

		DialogSession(const DialogSession&) = delete;
		DialogSession& operator=(const DialogSession&) = delete;

		// BUSY while any dialog is open, this one included; NOT_VISIBLE while
		// the menu is closed.
		Result Open(Client& a_client, const DialogInfo& a_info, Submit a_submit)
		{
			if (Active())
				return DMUI_RESULT_BUSY;
			if (!a_submit)
				return DMUI_RESULT_INVALID_ARGUMENT;
			auto native = detail::Sized<DMUI_DialogDescriptor>();
			native.kind = a_info.textBytes != 0 ? DMUI_DIALOG_KIND_TEXT_ENTRY : DMUI_DIALOG_KIND_CONFIRM;
			native.maximumTextBytes = a_info.textBytes;
			native.title = a_info.title.c_str();
			native.body = a_info.body.c_str();
			native.acceptLabel = a_info.acceptLabel.c_str();
			native.cancelLabel = a_info.cancelLabel.c_str();
			native.hint = a_info.hint.c_str();
			native.initialText = a_info.initialText.c_str();
			DMUI_DialogHandle handle{ DMUI_INVALID_DIALOG_HANDLE };
			if (const auto result = a_client.Call<&DMUI_HostAPI::requestDialog>(&native, &handle); result != DMUI_RESULT_OK)
				return result;
			m_client = &a_client;
			m_handle = handle;
			m_submit = std::move(a_submit);
			return DMUI_RESULT_OK;
		}

		// Call every frame while Active(). It runs the submit function when
		// the player accepts.
		void Poll() noexcept
		{
			while (Active())
			{
				auto event = detail::Sized<DMUI_DialogEvent>();
				if (PollEvent(event) != DMUI_RESULT_OK)
					return Cancel();
				if (event.kind == DMUI_DIALOG_EVENT_PENDING)
					return;
				if (event.kind != DMUI_DIALOG_EVENT_SUBMITTED)
					return Clear();

				std::optional<std::string> error;
				const auto ran = m_client->Guarded(m_client->m_id, "A dialog's submit function threw",
					[&] { error = m_submit(std::string_view{ m_text.data() }); });
				// A submission must be answered before the dialog can close.
				const auto accepted = ran && !error;
				const auto resolved = m_client->Call<&DMUI_HostAPI::resolveDialogSubmission>(
					m_handle, event.submissionId, accepted ? 1u : 0u, error ? error->c_str() : nullptr);
				if (!ran || resolved != DMUI_RESULT_OK)
					return Cancel();
			}
		}

		[[nodiscard]] bool Active() const noexcept { return m_client != nullptr; }

		void Cancel() noexcept
		{
			if (!Active())
				return;
			auto event = detail::Sized<DMUI_DialogEvent>();
			// BUSY means a submission waits; it is refused first.
			if (m_client->Call<&DMUI_HostAPI::cancelDialog>(m_handle) == DMUI_RESULT_BUSY &&
				PollEvent(event) == DMUI_RESULT_OK && event.kind == DMUI_DIALOG_EVENT_SUBMITTED &&
				m_client->Call<&DMUI_HostAPI::resolveDialogSubmission>(m_handle, event.submissionId, 0u, nullptr) == DMUI_RESULT_OK)
				m_client->Call<&DMUI_HostAPI::cancelDialog>(m_handle);
			// Reads the dialog's last event, which is what frees it.
			PollEvent(event);
			Clear();
		}

	private:
		// Leaves the text the player submitted in m_text.
		DMUI_Result PollEvent(DMUI_DialogEvent& a_event) noexcept
		{
			m_text[0] = '\0';
			auto result = m_client->Call<&DMUI_HostAPI::pollDialogEvent>(m_handle, &a_event, m_text.data(), static_cast<uint32_t>(m_text.size()));
			if (result != DMUI_RESULT_BUFFER_TOO_SMALL)
				return result;
			try
			{
				m_text.resize(a_event.requiredTextCapacity);
			}
			catch (...)
			{
				return DMUI_RESULT_RESOURCE_EXHAUSTED;
			}
			return m_client->Call<&DMUI_HostAPI::pollDialogEvent>(m_handle, &a_event, m_text.data(), static_cast<uint32_t>(m_text.size()));
		}

		void Clear() noexcept
		{
			m_client = nullptr;
			m_handle = DMUI_INVALID_DIALOG_HANDLE;
			m_submit = {};
		}

		Client* m_client{};
		DMUI_DialogHandle m_handle{ DMUI_INVALID_DIALOG_HANDLE };
		Submit m_submit;
		std::vector<char> m_text = std::vector<char>(256);
	};
}
