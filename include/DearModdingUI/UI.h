#pragma once

#include <DearModdingUI/Abi.h>
#include <DearModdingUI/CUIAPI.h>

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

// The drawing kit: C++ over the UI table in CUIAPI.h, which holds each call's
// full contract. A comment here says what an author needs at that call: what
// an empty or zero option means, and what the wrapper does for them.
//
// - Call these only from inside a page function given to Client::AddPage.
// - A scope (Section, Panel, Layout, Table, Field, Popup, Tooltip) is written
//   `if (ui::Section section{ "id", { ... } }) { ... }`. It ends at the closing
//   brace. The body runs only while it is visible.
// - An id comes first wherever one is required. A control then takes the
//   variable it edits in place. Options are a struct, always last.
// - A wrapper returns the useful value, never a result code. The first failure
//   in a page function is kept, named in the log, and disables the page.

#if defined(__clang__)
#define DMUI_LIFETIMEBOUND [[clang::lifetimebound]]
#elif defined(_MSC_VER)
#define DMUI_LIFETIMEBOUND [[msvc::lifetimebound]]
#else
#define DMUI_LIFETIMEBOUND
#endif

namespace dmui
{
	// Text for one call: a literal or a std::string, never copied. It must
	// outlive the call. Build options inside the call, or from strings that
	// stay alive; options kept from a temporary string dangle.
	class CStr
	{
	public:
		constexpr CStr() noexcept = default;
		constexpr CStr(std::nullptr_t) noexcept {}
		constexpr CStr(const char* a_text) noexcept :
			m_text(a_text) {}
		CStr(const std::string& a_text DMUI_LIFETIMEBOUND) noexcept :
			m_text(a_text.c_str()) {}

		[[nodiscard]] constexpr const char* c_str() const noexcept { return m_text; }
		[[nodiscard]] constexpr bool empty() const noexcept { return !m_text || !*m_text; }

	private:
		const char* m_text{};
	};

	// A list for one call: braces in the source, or anything contiguous built
	// at run time. Like CStr, it only points at the caller's elements.
	template <class T>
	class View
	{
	public:
		constexpr View() noexcept = default;
		constexpr View(std::initializer_list<T> a_list DMUI_LIFETIMEBOUND) noexcept :
			m_data(a_list.begin()), m_size(a_list.size()) {}
		template <class Range>
			requires std::convertible_to<const Range&, std::span<const T>>
		constexpr View(const Range& a_range DMUI_LIFETIMEBOUND) noexcept :
			m_data(std::span<const T>{ a_range }.data()), m_size(std::span<const T>{ a_range }.size()) {}

		[[nodiscard]] constexpr const T* data() const noexcept { return m_data; }
		[[nodiscard]] constexpr size_t size() const noexcept { return m_size; }
		[[nodiscard]] constexpr const T* begin() const noexcept { return m_data; }
		[[nodiscard]] constexpr const T* end() const noexcept { return m_data + m_size; }

	private:
		const T* m_data{};
		size_t m_size{};
	};

	struct ImageHandle
	{
		DMUI_ImageHandle value{ DMUI_INVALID_IMAGE_HANDLE };

		[[nodiscard]] explicit operator bool() const noexcept
		{
			return value != DMUI_INVALID_IMAGE_HANDLE;
		}
	};

	enum class Severity : uint32_t
	{
		kInfo = DMUI_SEVERITY_INFO,
		kSuccess = DMUI_SEVERITY_SUCCESS,
		kWarning = DMUI_SEVERITY_WARNING,
		kError = DMUI_SEVERITY_ERROR
	};

	enum class FontRole : uint32_t
	{
		kBody = DMUI_FONT_ROLE_BODY,
		kTitle = DMUI_FONT_ROLE_TITLE,
		kHeading = DMUI_FONT_ROLE_HEADING,
		kSubheading = DMUI_FONT_ROLE_SUBHEADING,
		kSubtext = DMUI_FONT_ROLE_SUBTEXT,
		kMonospace = DMUI_FONT_ROLE_MONOSPACE
	};

	// What a link or Client::OpenExternal opens. With no application, the OS
	// handler for the target opens it.
	struct ExternalOpen
	{
		DMUI_ExternalTargetKind kind{ DMUI_EXTERNAL_TARGET_URI };
		CStr target;
		CStr application;
		std::span<const char* const> arguments;
		CStr workingDirectory;
	};

	namespace detail
	{
		// A C struct with structSize filled in and every other field zero.
		template <class T>
		[[nodiscard]] constexpr T Sized() noexcept
		{
			T value{};
			value.structSize = sizeof(T);
			return value;
		}

		[[nodiscard]] inline DMUI_ExternalOpenDescriptor Native(const ExternalOpen& a_open) noexcept
		{
			auto native = Sized<DMUI_ExternalOpenDescriptor>();
			native.targetKind = a_open.kind;
			native.argumentCount = static_cast<uint32_t>(a_open.arguments.size());
			native.target = a_open.target.c_str();
			native.application = a_open.application.c_str();
			native.arguments = a_open.arguments.data();
			native.workingDirectory = a_open.workingDirectory.c_str();
			return native;
		}

		// Keeps the usual short conversion off the heap.
		template <class T, size_t N>
		class SmallArray
		{
		public:
			explicit SmallArray(size_t a_size) :
				m_size(a_size)
			{
				if (a_size > N)
					m_heap.resize(a_size);
			}

			[[nodiscard]] T* data() noexcept { return m_size > N ? m_heap.data() : m_inline.data(); }
			[[nodiscard]] size_t size() const noexcept { return m_size; }
			[[nodiscard]] T& operator[](size_t a_index) noexcept { return data()[a_index]; }

		private:
			size_t m_size;
			std::array<T, N> m_inline{};
			std::vector<T> m_heap;
		};

		template <class T>
		concept Scalar = std::is_arithmetic_v<T> && !std::same_as<T, bool> && !std::same_as<T, char>;
	}
}

namespace dmui::ui::detail
{
	using dmui::detail::Scalar;
	using dmui::detail::Sized;
	using dmui::detail::SmallArray;

	struct Context
	{
		const DMUI_UIAPI* api{};
		DMUI_ClientHandle client{ DMUI_INVALID_CLIENT_HANDLE };
		DMUI_Result result{ DMUI_RESULT_OK };
		uint32_t abiMinor{ DMUI_ABI_MINOR };
		DMUI_Result lastResult{ DMUI_RESULT_OK };
		// The call that produced result, for the log, and the id it was for
		// when the kit knows one that outlives the page function.
		const char* failedCall{};
		const char* failedId{};
		// Containers open in this page function; see Scope::Innermost.
		uint32_t containerDepth{};
	};

	inline thread_local Context* currentContext{};

	// Makes the UI table callable for the length of one page function.
	class ScopedContext
	{
	public:
		ScopedContext(
			const DMUI_UIAPI* a_api,
			DMUI_ClientHandle a_client,
			uint32_t a_abiMinor = DMUI_ABI_MINOR) noexcept :
			m_previous(currentContext),
			m_context{ a_api, a_client, DMUI_RESULT_OK, a_abiMinor }
		{
			currentContext = &m_context;
		}

		~ScopedContext() noexcept
		{
			currentContext = m_previous;
		}

		ScopedContext(const ScopedContext&) = delete;
		ScopedContext& operator=(const ScopedContext&) = delete;

		[[nodiscard]] DMUI_Result Result() const noexcept { return m_context.result; }
		[[nodiscard]] const char* FailedCall() const noexcept { return m_context.failedCall; }
		[[nodiscard]] const char* FailedId() const noexcept { return m_context.failedId; }

	private:
		Context* m_previous;
		Context m_context;
	};

	// Keeps the first failure; an old host or an unopened link is not one.
	inline void Record(DMUI_Result a_result, const char* a_call, const char* a_id = nullptr) noexcept
	{
		auto* const context = currentContext;
		if (!context || a_result == DMUI_RESULT_OK)
			return;
		context->lastResult = a_result;
		if (a_result != DMUI_RESULT_UNSUPPORTED_ABI &&
			!DMUI_IsFailedExternalOpen(a_result) &&
			context->result == DMUI_RESULT_OK)
		{
			context->result = a_result;
			context->failedCall = a_call;
			context->failedId = a_id;
		}
	}

	template <auto Slot, class... Arguments>
	[[nodiscard]] DMUI_Result Invoke(Arguments... a_arguments) noexcept
	{
		auto* const context = currentContext;
		if (!context || !context->api || context->client == DMUI_INVALID_CLIENT_HANDLE)
			return DMUI_RESULT_WRONG_THREAD;
		context->lastResult = DMUI_RESULT_OK;
		if (context->abiMinor < dmui::detail::SlotAbiMinor<Slot>)
			return DMUI_RESULT_UNSUPPORTED_ABI;
		return (context->api->*Slot)(context->client, a_arguments...);
	}
}

#include <DearModdingUI/UIChecked.generated.h>

namespace dmui::ui
{
	using dmui::CStr;
	using dmui::FontRole;
	using dmui::Severity;

	// The failure that will disable the page, or the latest soft one.
	[[nodiscard]] inline DMUI_Result LastResult() noexcept
	{
		const auto* const context = detail::currentContext;
		if (!context)
			return DMUI_RESULT_WRONG_THREAD;
		return context->result != DMUI_RESULT_OK ? context->result : context->lastResult;
	}

	enum class Tone : uint32_t
	{
		kInherit = DMUI_TONE_INHERIT,
		kMuted = DMUI_TONE_MUTED,
		kAccent = DMUI_TONE_ACCENT,
		kAccentMuted = DMUI_TONE_ACCENT_MUTED,
		kInfo = DMUI_TONE_INFO,
		kSuccess = DMUI_TONE_SUCCESS,
		kWarning = DMUI_TONE_WARNING,
		kError = DMUI_TONE_ERROR,
		kDisabled = DMUI_TONE_DISABLED
	};

	// Where a floating window opens: its pivot (0..1 of its size) sits at
	// position, in screen pixels.
	using Placement = DMUI_Placement;

	// ---- Cells ----

	// As large as its content.
	[[nodiscard]] constexpr DMUI_LayoutCell Fit() noexcept { return { DMUI_LAYOUT_CELL_FIT, 0.0f }; }
	// A share of the space left over.
	[[nodiscard]] constexpr DMUI_LayoutCell Fill(float a_weight = 1.0f) noexcept { return { DMUI_LAYOUT_CELL_FILL, a_weight }; }
	// A fixed size; one unit is the body font's height.
	[[nodiscard]] constexpr DMUI_LayoutCell Units(float a_units) noexcept { return { DMUI_LAYOUT_CELL_UNITS, a_units }; }

	using Cells = View<DMUI_LayoutCell>;

	enum class Direction : uint32_t
	{
		kHorizontal = DMUI_LAYOUT_HORIZONTAL,
		kVertical = DMUI_LAYOUT_VERTICAL
	};
	inline constexpr auto kHorizontal = Direction::kHorizontal;
	inline constexpr auto kVertical = Direction::kVertical;

	namespace detail
	{
		// Opens in a constructor, ends in the destructor, innermost first.
		class Scope
		{
		public:
			Scope(const Scope&) = delete;
			Scope& operator=(const Scope&) = delete;

		protected:
			enum class Nesting
			{
				// Holds content: Next() must be called on the innermost one.
				kContainer,
				// Changes how what follows draws, inside whatever is open.
				kModifier
			};

			Scope() noexcept = default;

			// The host opened a scope unless it never ran the begin.
			void Opened(DMUI_Result a_result, const char* a_call, Nesting a_nesting = Nesting::kContainer) noexcept
			{
				Record(a_result, a_call);
				m_open = a_result != DMUI_RESULT_WRONG_THREAD && a_result != DMUI_RESULT_UNSUPPORTED_ABI;
				m_container = a_nesting == Nesting::kContainer;
				if (m_open && m_container && currentContext)
					m_depth = ++currentContext->containerDepth;
			}

			// True once, for a scope that was open: the caller then sends its
			// end.
			[[nodiscard]] bool Leave() noexcept
			{
				if (!std::exchange(m_open, false))
					return false;
				if (m_container && currentContext)
					--currentContext->containerDepth;
				return true;
			}

			void Close(DMUI_UIScopeKind a_kind) noexcept
			{
				if (Leave())
					Record(checked::End(a_kind), "end");
			}

			[[nodiscard]] bool Innermost(const char* a_call) const noexcept
			{
				if (m_open && currentContext && currentContext->containerDepth == m_depth)
					return true;
				Record(DMUI_RESULT_UNBALANCED_SCOPE, a_call);
				return false;
			}

		private:
			bool m_open{};
			bool m_container{};
			uint32_t m_depth{};
		};

		// A scope with a body: `if (ui::X name{ ... }) { ... }`.
		class Container : public Scope
		{
		public:
			[[nodiscard]] explicit operator bool() const& noexcept { return m_visible; }
			// An unnamed scope would end before its body ran.
			explicit operator bool() const&& = delete;

		protected:
			void Opened(DMUI_Result a_result, uint32_t a_visible, const char* a_call) noexcept
			{
				Scope::Opened(a_result, a_call);
				m_visible = a_result == DMUI_RESULT_OK && a_visible != 0;
			}

		private:
			bool m_visible{};
		};
	}

	// ---- Scopes ----

	struct SectionOptions
	{
		// With no title and no icon the section is a plain rule.
		CStr title;
		// Empty lets the host pick one from the title; "none" draws none.
		CStr icon;
		// Shown after the title.
		std::optional<uint32_t> count;
		// Muted text at the right end of the header, such as a date.
		CStr detail;
		bool collapsible{};
		// Starts closed; the host remembers the player's choice after that.
		bool collapsed{};
	};

	class Section : public detail::Container
	{
	public:
		[[nodiscard]] explicit Section(CStr a_id, const SectionOptions& a_options = {}) noexcept
		{
			auto native = detail::Sized<DMUI_SectionDescriptor>();
			native.id = a_id.c_str();
			native.title = a_options.title.c_str();
			native.icon = a_options.icon.c_str();
			native.detail = a_options.detail.c_str();
			native.count = a_options.count.value_or(0u);
			native.flags =
				(a_options.count ? DMUI_SECTION_HAS_COUNT : 0u) |
				(a_options.collapsible ? DMUI_SECTION_COLLAPSIBLE : 0u) |
				(a_options.collapsed ? DMUI_SECTION_COLLAPSED : 0u);
			uint32_t visible{};
			const auto result = checked::BeginSection(&native, &visible);
			Opened(result, visible, "beginSection");
		}
		~Section() noexcept { Close(DMUI_UI_SCOPE_KIND_SECTION); }
	};

	struct PanelOptions
	{
		// Zero fits the content, or fills a Fill cell of a vertical layout.
		float heightUnits{};
		bool noBackground{};
		bool scrollable{};
	};

	// A boxed region as wide as its cell.
	class Panel : public detail::Container
	{
	public:
		[[nodiscard]] explicit Panel(CStr a_id, const PanelOptions& a_options = {}) noexcept
		{
			auto native = detail::Sized<DMUI_PanelDescriptor>();
			native.id = a_id.c_str();
			native.heightUnits = a_options.heightUnits;
			native.flags =
				(a_options.noBackground ? DMUI_PANEL_NO_BACKGROUND : 0u) |
				(a_options.scrollable ? DMUI_PANEL_SCROLLABLE : 0u);
			uint32_t visible{};
			const auto result = checked::BeginPanel(&native, &visible);
			Opened(result, visible, "beginPanel");
		}
		~Panel() noexcept { Close(DMUI_UI_SCOPE_KIND_PANEL); }
	};

	// Cells side by side, or stacked with kVertical. Call Next() before each
	// cell's content.
	class Layout : public detail::Container
	{
	public:
		[[nodiscard]] Layout(CStr a_id, Direction a_direction, Cells a_cells) noexcept
		{
			auto native = detail::Sized<DMUI_LayoutDescriptor>();
			native.id = a_id.c_str();
			native.direction = static_cast<DMUI_LayoutDirection>(a_direction);
			native.cells = a_cells.data();
			native.cellCount = static_cast<uint32_t>(a_cells.size());
			uint32_t visible{};
			const auto result = checked::BeginLayout(&native, &visible);
			Opened(result, visible, "beginLayout");
		}
		[[nodiscard]] Layout(CStr a_id, Cells a_cells) noexcept :
			Layout(a_id, Direction::kHorizontal, a_cells) {}
		~Layout() noexcept { Close(DMUI_UI_SCOPE_KIND_LAYOUT); }

		// Reported, and not sent, when another container is open inside this
		// one.
		void Next() const noexcept
		{
			if (Innermost("Layout::Next"))
				detail::Record(checked::NextCell(nullptr), "nextCell");
		}
	};

	struct Column
	{
		CStr label;
		DMUI_LayoutCell cell{ Fill() };
		// The column a sortable table starts sorted by.
		bool defaultSort{};
		// Its first direction.
		bool descending{};
	};

	using Columns = View<Column>;

	struct TableOptions
	{
		// How many rows the client has; Rows() then says which to draw. Zero
		// means the client draws every row itself.
		size_t rowCount{};
		// Zero shows every row, or fills a Fill cell of a vertical layout.
		float heightUnits{};
		bool sortable{};
		// A third header click returns the table to unsorted.
		bool sortClearable{};
		bool noHeader{};
		Columns columns;
	};

	struct CellOptions
	{
		// Packed 0xRRGGBBAA. Zero draws none.
		uint32_t background{};
	};

	// Call Next() before each cell's content, column by column.
	class Table : public detail::Container
	{
	public:
		class RowRange
		{
		public:
			class Iterator
			{
			public:
				constexpr explicit Iterator(size_t a_index) noexcept :
					m_index(a_index) {}
				[[nodiscard]] constexpr size_t operator*() const noexcept { return m_index; }
				constexpr Iterator& operator++() noexcept
				{
					++m_index;
					return *this;
				}
				[[nodiscard]] constexpr bool operator==(const Iterator&) const noexcept = default;

			private:
				size_t m_index;
			};

			constexpr RowRange(size_t a_first, size_t a_last) noexcept :
				m_first(a_first), m_last(a_last) {}
			[[nodiscard]] constexpr Iterator begin() const noexcept { return Iterator{ m_first }; }
			[[nodiscard]] constexpr Iterator end() const noexcept { return Iterator{ m_last }; }

		private:
			size_t m_first;
			size_t m_last;
		};

		[[nodiscard]] explicit Table(CStr a_id, const TableOptions& a_options) noexcept
		{
			detail::SmallArray<DMUI_TableColumn, DMUI_LAYOUT_MAX_CELLS> columns{ a_options.columns.size() };
			size_t index{};
			for (const auto& column : a_options.columns)
			{
				auto& native = columns[index++];
				native = detail::Sized<DMUI_TableColumn>();
				native.label = column.label.empty() ? "" : column.label.c_str();
				native.cell = column.cell;
				native.flags =
					(column.defaultSort ? DMUI_TABLE_COLUMN_DEFAULT_SORT : 0u) |
					(column.descending ? DMUI_TABLE_COLUMN_DESCENDING : 0u);
			}
			auto native = detail::Sized<DMUI_TableDescriptor>();
			native.id = a_id.c_str();
			native.columns = columns.data();
			native.columnCount = static_cast<uint32_t>(columns.size());
			// The contract's count is 32-bit; more rows than that cannot be
			// reported.
			native.rowCount = a_options.rowCount > UINT32_MAX ? UINT32_MAX : static_cast<uint32_t>(a_options.rowCount);
			native.heightUnits = a_options.heightUnits;
			native.flags =
				(a_options.sortable ? DMUI_TABLE_SORTABLE : 0u) |
				(a_options.sortClearable ? DMUI_TABLE_SORT_CLEARABLE : 0u) |
				(a_options.noHeader ? DMUI_TABLE_NO_HEADER : 0u);
			uint32_t visible{};
			const auto result = checked::BeginTable(&native, &m_result, &visible);
			Opened(result, visible, "beginTable");
		}
		~Table() noexcept { Close(DMUI_UI_SCOPE_KIND_TABLE); }

		// Reported, and not sent, when another container is open inside this
		// one.
		void Next(const CellOptions& a_options = {}) const noexcept
		{
			if (!Innermost("Table::Next"))
				return;
			auto native = detail::Sized<DMUI_CellOptions>();
			native.background = a_options.background;
			detail::Record(checked::NextCell(a_options.background ? &native : nullptr), "nextCell");
		}

		// The indexes of the rows to draw this frame.
		[[nodiscard]] RowRange Rows() const noexcept { return { m_result.firstRow, m_result.lastRow }; }
		// Empty while the table is unsorted.
		[[nodiscard]] std::optional<uint32_t> SortColumn() const noexcept
		{
			return m_result.sortColumn == DMUI_TABLE_NO_SORT ? std::nullopt : std::optional{ m_result.sortColumn };
		}
		[[nodiscard]] bool SortDescending() const noexcept { return m_result.sortDescending != 0; }
		// True on the frame the order changes.
		[[nodiscard]] bool SortChanged() const noexcept { return m_result.sortChanged != 0; }

	private:
		DMUI_TableResult m_result{ detail::Sized<DMUI_TableResult>() };
	};

	struct FieldOptions
	{
		// Required unless fullSpan gives the client the whole row.
		CStr label;
		CStr help;
		bool fullSpan{};
		// The value differs from its default: the row shows Reset.
		bool changed{};
		// Run when the player presses the row's Reset.
		std::function<void()> onReset;
	};

	// A hand-written row: the host draws the label, the client the controls.
	class Field : public detail::Container
	{
	public:
		[[nodiscard]] explicit Field(CStr a_id, FieldOptions a_options) noexcept :
			m_onReset(std::move(a_options.onReset))
		{
			auto native = detail::Sized<DMUI_FieldDescriptor>();
			native.id = a_id.c_str();
			native.label = a_options.label.c_str();
			native.help = a_options.help.c_str();
			native.layout = a_options.fullSpan ? DMUI_FIELD_LAYOUT_FULL_SPAN : DMUI_FIELD_LAYOUT_LABEL_VALUE;
			native.flags = a_options.changed ? DMUI_FIELD_CHANGED : 0u;
			uint32_t visible{};
			const auto result = checked::BeginField(&native, &visible);
			Opened(result, visible, "beginField");
		}

		~Field() noexcept
		{
			if (!Leave())
				return;
			uint32_t reset{};
			detail::Record(checked::EndField(&reset), "endField");
			if (reset == 0 || !m_onReset)
				return;
			// An exception here is the page's failure, not a crash.
			try
			{
				m_onReset();
			}
			catch (...)
			{
				detail::Record(DMUI_RESULT_CALLBACK_FAILED, "Field::onReset");
			}
		}

		// A message shown with this row until it ends. Empty text clears it.
		void Feedback(Severity a_severity, CStr a_message) const noexcept
		{
			auto native = detail::Sized<DMUI_FieldFeedback>();
			native.severity = static_cast<DMUI_Severity>(a_severity);
			native.message = a_message.c_str();
			detail::Record(checked::SetFieldFeedback(&native), "setFieldFeedback");
		}

	private:
		std::function<void()> m_onReset;
	};

	struct PopupOptions
	{
		// Empty opens under the last piece drawn.
		std::optional<Placement> placement;
	};

	// Shown while a_open is true. The host sets it false when the player
	// dismisses the popup.
	class Popup : public detail::Container
	{
	public:
		[[nodiscard]] Popup(CStr a_id, bool& a_open, const PopupOptions& a_options = {}) noexcept
		{
			auto native = detail::Sized<DMUI_PopupDescriptor>();
			native.id = a_id.c_str();
			native.placement = a_options.placement ? &*a_options.placement : nullptr;
			uint32_t open = a_open ? 1u : 0u;
			uint32_t visible{};
			const auto result = checked::BeginPopup(&native, &open, &visible);
			Opened(result, visible, "beginPopup");
			a_open = open != 0;
		}
		~Popup() noexcept { Close(DMUI_UI_SCOPE_KIND_POPUP); }
	};

	struct TooltipOptions
	{
		// Empty is a tooltip for the last piece drawn, shown while it is
		// hovered. A placement shows it there at once.
		std::optional<Placement> placement;
	};

	class Tooltip : public detail::Container
	{
	public:
		[[nodiscard]] explicit Tooltip(const TooltipOptions& a_options = {}) noexcept
		{
			auto native = detail::Sized<DMUI_TooltipOptions>();
			native.placement = a_options.placement ? &*a_options.placement : nullptr;
			uint32_t visible{};
			const auto result = checked::BeginTooltip(&native, &visible);
			Opened(result, visible, "beginTooltip");
		}
		~Tooltip() noexcept { Close(DMUI_UI_SCOPE_KIND_TOOLTIP); }
	};

	// The three below have no body of their own. Declare one inside an existing
	// block and it applies to the rest of that block:
	// `const ui::Disabled disabled{ busy };`.

	// Greys out and blocks what follows. False changes nothing, so a condition
	// can be passed as is.
	class Disabled : public detail::Scope
	{
	public:
		[[nodiscard]] explicit Disabled(bool a_disabled = true) noexcept
		{
			Opened(checked::BeginDisabled(a_disabled ? 1u : 0u), "beginDisabled", Nesting::kModifier);
		}
		~Disabled() noexcept { Close(DMUI_UI_SCOPE_KIND_DISABLED); }
	};

	class Font : public detail::Scope
	{
	public:
		[[nodiscard]] explicit Font(FontRole a_role) noexcept
		{
			Opened(checked::PushFont(static_cast<DMUI_FontRole>(a_role)), "pushFont", Nesting::kModifier);
		}
		~Font() noexcept { Close(DMUI_UI_SCOPE_KIND_FONT); }
	};

	// Lets the same ids repeat, once per loop iteration.
	class Id : public detail::Scope
	{
	public:
		[[nodiscard]] explicit Id(std::string_view a_text) noexcept
		{
			Opened(checked::PushID(a_text.data(), a_text.size()), "pushID", Nesting::kModifier);
		}
		// A number, an enum, or an object's address; text takes the one above.
		template <class T>
			requires(std::integral<T> || std::is_pointer_v<T> || std::is_enum_v<T>) &&
				(!std::convertible_to<T, std::string_view>)
		[[nodiscard]] explicit Id(T a_value) noexcept
		{
			Opened(checked::PushID(&a_value, sizeof(a_value)), "pushID", Nesting::kModifier);
		}
		~Id() noexcept { Close(DMUI_UI_SCOPE_KIND_ID); }
	};

	// ---- Controls ----

	// What an edit did this frame. True when the value changed.
	struct Edit
	{
		bool changed{};
		// The edit ended: a drag was released, a typed value was entered.
		bool completed{};

		[[nodiscard]] constexpr explicit operator bool() const noexcept { return changed; }
	};

	struct ToggleOptions
	{
		// Text beside the box that toggles it too.
		CStr label;
	};

	inline Edit Toggle(CStr a_id, bool& a_value, const ToggleOptions& a_options = {}) noexcept
	{
		auto native = detail::Sized<DMUI_ToggleDescriptor>();
		native.id = a_id.c_str();
		native.label = a_options.label.c_str();
		native.value = a_value ? 1u : 0u;
		auto result = detail::Sized<DMUI_ToggleResult>();
		detail::Record(checked::Toggle(&native, &result), "toggle");
		if (result.changed != 0)
			a_value = result.value != 0;
		return { result.changed != 0, result.completed != 0 };
	}

	// An optional number a literal can set: `.max = 100` on a float. A fraction
	// for a whole-number type does not compile.
	template <detail::Scalar T>
	struct Bound
	{
		constexpr Bound() noexcept = default;
		template <detail::Scalar U>
			requires std::floating_point<T> || std::integral<U>
		constexpr Bound(U a_value) noexcept :
			value(static_cast<T>(a_value)), set(true) {}

		T value{};
		bool set{};
	};

	enum class NumericStyle : uint32_t
	{
		// A slider when both bounds are given, otherwise a typed input.
		kAuto,
		kSlider,
		kDrag,
		kInput
	};

	template <detail::Scalar T>
	struct NumericOptions
	{
		Bound<T> min;
		Bound<T> max;
		// Every edit snaps to stepOrigin + n * step.
		Bound<T> step;
		T stepOrigin{};
		// printf-style with one conversion, such as "%.2f"; empty is the
		// type's default.
		CStr format;
		// Appended with no space added, such as "m".
		CStr unit;
		NumericStyle style{ NumericStyle::kAuto };
		// Keeps typed values inside the bounds too.
		bool clamp{};
		// A slider that covers its range by powers.
		bool logarithmic{};
		// For kDrag. Zero is the host default.
		float dragSpeed{};
	};

	// The bounds and format of every component of a Vector.
	template <detail::Scalar T>
	struct VectorOptions
	{
		Bound<T> min;
		Bound<T> max;
		Bound<T> step;
		T stepOrigin{};
		CStr format;
		CStr unit;
		bool clamp{};
	};

	namespace detail
	{
		template <Scalar T>
		[[nodiscard]] constexpr DMUI_NumericType NumericTypeOf() noexcept
		{
			if (std::floating_point<T>)
				return sizeof(T) == sizeof(float) ? DMUI_NUMERIC_TYPE_FLOAT : DMUI_NUMERIC_TYPE_DOUBLE;
			switch (sizeof(T))
			{
			case 1:
				return std::is_signed_v<T> ? DMUI_NUMERIC_TYPE_S8 : DMUI_NUMERIC_TYPE_U8;
			case 2:
				return std::is_signed_v<T> ? DMUI_NUMERIC_TYPE_S16 : DMUI_NUMERIC_TYPE_U16;
			case 4:
				return std::is_signed_v<T> ? DMUI_NUMERIC_TYPE_S32 : DMUI_NUMERIC_TYPE_U32;
			default:
				return std::is_signed_v<T> ? DMUI_NUMERIC_TYPE_S64 : DMUI_NUMERIC_TYPE_U64;
			}
		}

		template <Scalar T>
		[[nodiscard]] constexpr DMUI_NumericValue ToNumeric(T a_value) noexcept
		{
			DMUI_NumericValue value{};
			if (std::floating_point<T>)
				value.f = static_cast<double>(a_value);
			else if (std::is_signed_v<T>)
				value.i = static_cast<int64_t>(a_value);
			else
				value.u = static_cast<uint64_t>(a_value);
			return value;
		}

		template <Scalar T>
		[[nodiscard]] constexpr T FromNumeric(DMUI_NumericValue a_value) noexcept
		{
			if (std::floating_point<T>)
				return static_cast<T>(a_value.f);
			return std::is_signed_v<T> ? static_cast<T>(a_value.i) : static_cast<T>(a_value.u);
		}

		// Options is NumericOptions or VectorOptions, which share these
		// members.
		template <class Options>
		[[nodiscard]] constexpr DMUI_NumericFlags BoundFlags(const Options& a_options) noexcept
		{
			return (a_options.min.set ? DMUI_NUMERIC_HAS_MINIMUM : 0u) |
				(a_options.max.set ? DMUI_NUMERIC_HAS_MAXIMUM : 0u) |
				(a_options.step.set ? DMUI_NUMERIC_HAS_STEP : 0u) |
				(a_options.clamp ? DMUI_NUMERIC_CLAMP : 0u);
		}

		[[nodiscard]] constexpr DMUI_NumericPresentation Presentation(NumericStyle a_style, bool a_bounded) noexcept
		{
			switch (a_style)
			{
			case NumericStyle::kSlider:
				return DMUI_NUMERIC_PRESENTATION_SLIDER;
			case NumericStyle::kDrag:
				return DMUI_NUMERIC_PRESENTATION_DRAG;
			case NumericStyle::kInput:
				return DMUI_NUMERIC_PRESENTATION_INPUT;
			default:
				return a_bounded ? DMUI_NUMERIC_PRESENTATION_SLIDER : DMUI_NUMERIC_PRESENTATION_INPUT;
			}
		}

		template <Scalar T>
		[[nodiscard]] constexpr DMUI_NumericDescriptor NativeNumeric(CStr a_id, T a_value, const NumericOptions<T>& a_options) noexcept
		{
			auto native = Sized<DMUI_NumericDescriptor>();
			native.id = a_id.c_str();
			native.type = NumericTypeOf<T>();
			native.presentation = Presentation(a_options.style, a_options.min.set && a_options.max.set);
			native.flags = BoundFlags(a_options) | (a_options.logarithmic ? DMUI_NUMERIC_LOGARITHMIC : 0u);
			native.dragSpeed = a_options.dragSpeed;
			native.format = a_options.format.c_str();
			native.unit = a_options.unit.c_str();
			native.value = ToNumeric(a_value);
			native.minimum = ToNumeric(a_options.min.value);
			native.maximum = ToNumeric(a_options.max.value);
			native.step = ToNumeric(a_options.step.value);
			native.stepOrigin = ToNumeric(a_options.stepOrigin);
			return native;
		}

		template <Scalar T, size_t N>
		[[nodiscard]] constexpr DMUI_VectorDescriptor NativeVector(CStr a_id, const std::array<T, N>& a_values, const VectorOptions<T>& a_options) noexcept
		{
			auto native = Sized<DMUI_VectorDescriptor>();
			native.id = a_id.c_str();
			native.type = NumericTypeOf<T>();
			native.flags = BoundFlags(a_options);
			native.componentCount = static_cast<uint32_t>(N);
			native.format = a_options.format.c_str();
			native.unit = a_options.unit.c_str();
			for (size_t i = 0; i < N; ++i)
				native.values[i] = ToNumeric(a_values[i]);
			native.minimum = ToNumeric(a_options.min.value);
			native.maximum = ToNumeric(a_options.max.value);
			native.step = ToNumeric(a_options.step.value);
			native.stepOrigin = ToNumeric(a_options.stepOrigin);
			return native;
		}
	}

	template <detail::Scalar T>
	Edit Numeric(CStr a_id, T& a_value, const NumericOptions<std::type_identity_t<T>>& a_options = {}) noexcept
	{
		const auto native = detail::NativeNumeric(a_id, a_value, a_options);
		auto result = detail::Sized<DMUI_NumericResult>();
		detail::Record(checked::Numeric(&native, &result), "numeric");
		if (result.changed != 0)
			a_value = detail::FromNumeric<T>(result.value);
		return { result.changed != 0, result.completed != 0 };
	}

	// Two to four numbers of one type, in equal cells.
	template <detail::Scalar T, size_t N>
		requires(N >= 2 && N <= 4)
	Edit Vector(CStr a_id, std::array<T, N>& a_values, const VectorOptions<std::type_identity_t<T>>& a_options = {}) noexcept
	{
		const auto native = detail::NativeVector(a_id, a_values, a_options);
		auto result = detail::Sized<DMUI_VectorResult>();
		detail::Record(checked::Vector(&native, &result), "vector");
		if (result.changed != 0)
		{
			for (size_t i = 0; i < N; ++i)
				a_values[i] = detail::FromNumeric<T>(result.values[i]);
		}
		return { result.changed != 0, result.completed != 0 };
	}

	enum class ChoiceStyle : uint32_t
	{
		kDropdown = DMUI_CHOICE_PRESENTATION_DROPDOWN,
		kButtons = DMUI_CHOICE_PRESENTATION_BUTTONS,
		kList = DMUI_CHOICE_PRESENTATION_LIST
	};

	// One thing to pick, and the value picking it stores.
	template <class V>
	struct ChoiceOption
	{
		V value{};
		CStr label;
		CStr tooltip;
		// False shows the option but it cannot be chosen.
		bool enabled{ true };
	};

	namespace detail
	{
		template <class V>
		[[nodiscard]] constexpr DMUI_ChoiceOption Native(const ChoiceOption<V>& a_option) noexcept
		{
			auto native = Sized<DMUI_ChoiceOption>();
			native.label = a_option.label.c_str();
			native.tooltip = a_option.tooltip.c_str();
			native.enabled = a_option.enabled ? 1u : 0u;
			return native;
		}
	}

	struct ChoiceOptions
	{
		ChoiceStyle style{ ChoiceStyle::kDropdown };
		// Shown when the variable holds none of the options' values.
		CStr unmatchedLabel;
	};

	// Stores the picked option's value. A variable that matches no option is
	// left alone.
	template <class V, class Range>
		requires std::equality_comparable<V> && std::convertible_to<const Range&, std::span<const ChoiceOption<V>>>
	Edit Choice(CStr a_id, V& a_value, const Range& a_choices, const ChoiceOptions& a_options = {})
	{
		const std::span<const ChoiceOption<V>> choices{ a_choices };
		detail::SmallArray<DMUI_ChoiceOption, 16> natives{ choices.size() };
		int32_t selected{ -1 };
		for (size_t i = 0; i < choices.size(); ++i)
		{
			natives[i] = detail::Native(choices[i]);
			if (selected < 0 && choices[i].value == a_value)
				selected = static_cast<int32_t>(i);
		}
		auto native = detail::Sized<DMUI_ChoiceDescriptor>();
		native.id = a_id.c_str();
		native.options = natives.data();
		native.optionCount = static_cast<uint32_t>(natives.size());
		native.unmatchedLabel = a_options.unmatchedLabel.c_str();
		native.selected = selected;
		native.presentation = static_cast<DMUI_ChoicePresentation>(a_options.style);
		auto result = detail::Sized<DMUI_ChoiceResult>();
		detail::Record(checked::Choice(&native, &result), "choice");
		const auto picked = result.changed != 0 && result.selected >= 0 &&
			static_cast<size_t>(result.selected) < choices.size();
		if (picked)
			a_value = choices[static_cast<size_t>(result.selected)].value;
		return { picked, picked && result.completed != 0 };
	}

	struct ColorPreset
	{
		CStr name;
		uint32_t rgba{};
		CStr tooltip;
	};

	namespace detail
	{
		[[nodiscard]] constexpr DMUI_ColorPreset Native(const ColorPreset& a_preset) noexcept
		{
			auto native = Sized<DMUI_ColorPreset>();
			native.name = a_preset.name.c_str();
			native.tooltip = a_preset.tooltip.c_str();
			native.rgba = a_preset.rgba;
			return native;
		}
	}

	struct ColorEditOptions
	{
		// Edit the alpha byte too; without it alpha passes through unchanged.
		bool alpha{};
		// Swatches under the edit, at most 64.
		View<ColorPreset> presets;
		CStr presetsLabel;
	};

	// a_rgba is packed 0xRRGGBBAA.
	inline Edit ColorEdit(CStr a_id, uint32_t& a_rgba, const ColorEditOptions& a_options = {})
	{
		detail::SmallArray<DMUI_ColorPreset, 16> presets{ a_options.presets.size() };
		for (size_t i = 0; i < a_options.presets.size(); ++i)
			presets[i] = detail::Native(a_options.presets.data()[i]);
		auto native = detail::Sized<DMUI_ColorEditDescriptor>();
		native.id = a_id.c_str();
		native.presets = presets.data();
		native.presetCount = static_cast<uint32_t>(presets.size());
		native.presetsLabel = a_options.presetsLabel.c_str();
		native.rgba = a_rgba;
		native.flags = a_options.alpha ? DMUI_COLOR_EDIT_ALPHA : 0u;
		auto result = detail::Sized<DMUI_ColorEditResult>();
		detail::Record(checked::ColorEdit(&native, &result), "colorEdit");
		if (result.changed != 0)
			a_rgba = result.rgba;
		return { result.changed != 0, result.completed != 0 };
	}

	struct KeyCaptureOptions
	{
		// Shown instead of the chord, for bindings that are not host chords.
		CStr displayText;
		CStr tooltip;
		// Explains a conflict or an invalid binding and tints the control.
		CStr warning;
		// Capture a controller chord instead of keyboard and mouse.
		bool gamepad{};
		// Adds an unbind button while bound.
		bool allowClear{};
		bool readOnly{};
	};

	namespace detail
	{
		[[nodiscard]] constexpr DMUI_KeyCaptureDescriptor NativeKeyCapture(CStr a_id, CStr a_chord, const KeyCaptureOptions& a_options) noexcept
		{
			auto native = Sized<DMUI_KeyCaptureDescriptor>();
			native.id = a_id.c_str();
			native.binding = a_chord.c_str();
			native.displayText = a_options.displayText.c_str();
			native.tooltip = a_options.tooltip.c_str();
			native.warning = a_options.warning.c_str();
			native.slot = a_options.gamepad ? DMUI_KEY_CAPTURE_SLOT_GAMEPAD : DMUI_KEY_CAPTURE_SLOT_KEYBOARD_MOUSE;
			native.flags =
				(a_options.allowClear ? DMUI_KEY_CAPTURE_ALLOW_CLEAR : 0u) |
				(a_options.readOnly ? DMUI_KEY_CAPTURE_READ_ONLY : 0u);
			return native;
		}
	}

	// a_chord is text such as "Ctrl+F5"; empty or "none" is unbound.
	inline Edit KeyCapture(CStr a_id, std::string& a_chord, const KeyCaptureOptions& a_options = {})
	{
		const auto native = detail::NativeKeyCapture(a_id, a_chord, a_options);
		auto result = detail::Sized<DMUI_KeyCaptureResult>();
		detail::Record(checked::KeyCapture(&native, &result), "keyCapture");
		if (result.changed != 0)
			a_chord.assign(result.chord, strnlen(result.chord, sizeof(result.chord)));
		return { result.changed != 0, result.completed != 0 };
	}

	struct StringListOptions
	{
		// The empty add input's hint.
		CStr addHint;
		// Limit on a new item, in bytes; zero is unlimited.
		uint32_t maxBytes{};
	};

	// Applies the player's add or remove to a_items.
	inline Edit StringList(CStr a_id, std::vector<std::string>& a_items, const StringListOptions& a_options = {})
	{
		detail::SmallArray<const char*, 32> items{ a_items.size() };
		for (size_t i = 0; i < a_items.size(); ++i)
			items[i] = a_items[i].c_str();
		auto native = detail::Sized<DMUI_StringListDescriptor>();
		native.id = a_id.c_str();
		native.items = items.data();
		native.itemCount = static_cast<uint32_t>(items.size());
		native.addHint = a_options.addHint.c_str();
		native.maxBytes = a_options.maxBytes;
		auto result = detail::Sized<DMUI_StringListResult>();
		detail::Record(checked::StringList(&native, &result), "stringList");
		if (result.event == DMUI_STRING_LIST_EVENT_ADDED && result.added)
			a_items.emplace_back(result.added);
		else if (result.event == DMUI_STRING_LIST_EVENT_REMOVED && result.index < a_items.size())
			a_items.erase(a_items.begin() + static_cast<std::ptrdiff_t>(result.index));
		else
			return {};
		return { true, true };
	}

	// ---- Pieces ----

	using TextSpan = DMUI_TextSpan;

	// How one stretch of text looks; see MakeSpan.
	struct SpanStyle
	{
		Tone tone{ Tone::kInherit };
		Tone background{ Tone::kInherit };
		// Packed 0xRRGGBBAA; each replaces its tone.
		std::optional<uint32_t> color;
		std::optional<uint32_t> backgroundColor;
		std::optional<FontRole> role;
		// Makes a text view report hover and click on the span, with this id.
		std::optional<uint64_t> interactiveId;
		bool bold{};
		bool italic{};
		bool underline{};
		bool strikethrough{};
	};

	// a_offset and a_length are bytes of the text the span is drawn with.
	[[nodiscard]] constexpr TextSpan MakeSpan(size_t a_offset, size_t a_length, const SpanStyle& a_style) noexcept
	{
		auto span = detail::Sized<DMUI_TextSpan>();
		span.offset = a_offset;
		span.length = a_length;
		span.foreground = static_cast<DMUI_Tone>(a_style.tone);
		span.background = static_cast<DMUI_Tone>(a_style.background);
		span.foregroundColor = a_style.color.value_or(0u);
		span.backgroundColor = a_style.backgroundColor.value_or(0u);
		span.role = static_cast<DMUI_FontRole>(a_style.role.value_or(FontRole::kBody));
		span.userId = a_style.interactiveId.value_or(0u);
		span.flags =
			(a_style.bold ? DMUI_TEXT_SPAN_BOLD : 0u) |
			(a_style.italic ? DMUI_TEXT_SPAN_ITALIC : 0u) |
			(a_style.underline ? DMUI_TEXT_SPAN_UNDERLINE : 0u) |
			(a_style.strikethrough ? DMUI_TEXT_SPAN_STRIKETHROUGH : 0u) |
			(a_style.interactiveId ? DMUI_TEXT_SPAN_INTERACTIVE : 0u) |
			(a_style.role ? DMUI_TEXT_SPAN_HAS_ROLE : 0u) |
			(a_style.color ? DMUI_TEXT_SPAN_CUSTOM_FOREGROUND : 0u) |
			(a_style.backgroundColor ? DMUI_TEXT_SPAN_CUSTOM_BACKGROUND : 0u);
		return span;
	}

	enum class TextAlign : uint32_t
	{
		kStart = DMUI_TEXT_ALIGN_START,
		kCenter = DMUI_TEXT_ALIGN_CENTER,
		kEnd = DMUI_TEXT_ALIGN_END
	};

	struct TextOptions
	{
		// Colors text outside every span, and fills a badge.
		Tone tone{ Tone::kInherit };
		TextAlign align{ TextAlign::kStart };
		// Break lines at the cell's edge.
		bool wrap{};
		bool bullet{};
		// A short label on a filled pill.
		bool badge{};
		// Styled stretches, sorted and not overlapping.
		std::span<const TextSpan> spans;
	};

	// Drawn as written: nothing in the text is a format.
	inline void Text(std::string_view a_text, const TextOptions& a_options = {}) noexcept
	{
		auto native = detail::Sized<DMUI_TextOptions>();
		native.tone = static_cast<DMUI_Tone>(a_options.tone);
		native.align = static_cast<DMUI_TextAlign>(a_options.align);
		native.style = a_options.badge ? DMUI_TEXT_STYLE_BADGE : DMUI_TEXT_STYLE_PLAIN;
		native.flags =
			(a_options.wrap ? DMUI_TEXT_OPTION_WRAP : 0u) |
			(a_options.bullet ? DMUI_TEXT_OPTION_BULLET : 0u);
		detail::Record(
			checked::Text(a_text.empty() ? "" : a_text.data(), a_text.size(), a_options.spans.data(),
				static_cast<uint32_t>(a_options.spans.size()), &native),
			"text");
	}

	enum class ButtonStyle : uint32_t
	{
		kDefault = DMUI_BUTTON_STYLE_DEFAULT,
		kPrimary = DMUI_BUTTON_STYLE_PRIMARY,
		kSubtle = DMUI_BUTTON_STYLE_SUBTLE
	};

	struct ButtonOptions
	{
		CStr label;
		CStr icon;
		// Needed only when the label is empty or repeats in the same place.
		CStr id;
		// Also shown while the button is disabled.
		CStr tooltip;
		ButtonStyle style{ ButtonStyle::kDefault };
		bool enabled{ true };
	};

	// True on the frame the button is activated.
	inline bool Button(const ButtonOptions& a_options) noexcept
	{
		auto native = detail::Sized<DMUI_ButtonDescriptor>();
		native.id = a_options.id.c_str();
		native.label = a_options.label.c_str();
		native.icon = a_options.icon.c_str();
		native.tooltip = a_options.tooltip.c_str();
		native.style = static_cast<DMUI_ButtonStyle>(a_options.style);
		native.enabled = a_options.enabled ? 1u : 0u;
		uint32_t pressed{};
		detail::Record(checked::Button(&native, &pressed), "button");
		return pressed != 0;
	}

	// A row the player can click, highlighted while a_selected. True when
	// clicked; the client changes the selection.
	inline bool Selectable(CStr a_label, bool a_selected = false) noexcept
	{
		uint32_t pressed{};
		detail::Record(checked::Selectable(a_label.c_str(), a_selected ? 1u : 0u, nullptr, &pressed), "selectable");
		return pressed != 0;
	}

	struct ProgressBarOptions
	{
		// Drawn over the bar.
		CStr overlayText;
		Tone tone{ Tone::kInherit };
	};

	// a_fraction runs from 0 to 1.
	inline void ProgressBar(float a_fraction, const ProgressBarOptions& a_options = {}) noexcept
	{
		auto native = detail::Sized<DMUI_ProgressBarOptions>();
		native.overlayText = a_options.overlayText.c_str();
		native.tone = static_cast<DMUI_Tone>(a_options.tone);
		detail::Record(checked::ProgressBar(a_fraction, &native), "progressBar");
	}

	struct SpinnerOptions
	{
		// Zero is the line height.
		float sizeUnits{};
	};

	// A busy indicator with no progress value.
	inline void Spinner(CStr a_id, const SpinnerOptions& a_options = {}) noexcept
	{
		auto native = detail::Sized<DMUI_SpinnerDescriptor>();
		native.id = a_id.c_str();
		native.sizeUnits = a_options.sizeUnits;
		detail::Record(checked::Spinner(&native), "spinner");
	}

	struct ImageOptions
	{
		// Zero is the image's own height. It keeps its shape and fits its cell.
		float heightUnits{};
		// The part of the image to show, as fractions of it.
		Vec2 uv0{ 0.0f, 0.0f };
		Vec2 uv1{ 1.0f, 1.0f };
		// Packed 0xRRGGBBAA; zero is no tint.
		uint32_t tint{};
	};

	// False, without a failure, while the image is loading, failed, or
	// invalidated.
	inline bool Image(ImageHandle a_image, const ImageOptions& a_options = {}) noexcept
	{
		auto native = detail::Sized<DMUI_ImageDrawOptions>();
		native.heightUnits = a_options.heightUnits;
		native.uv0 = a_options.uv0;
		native.uv1 = a_options.uv1;
		native.tint = a_options.tint;
		uint32_t drawn{};
		detail::Record(checked::Image(a_image.value, &native, &drawn), "image");
		return drawn != 0;
	}

	struct PlotLine
	{
		float value{};
		// Packed 0xRRGGBBAA.
		uint32_t color{};
	};

	struct PlotOptions
	{
		// The sample values at the bottom and the top of the plot.
		float min{};
		float max{ 1.0f };
		// Zero is the host default.
		float heightUnits{};
		// Where the ring of samples starts.
		uint32_t sampleOffset{};
		CStr overlayText;
		Tone tone{ Tone::kInherit };
		// Horizontal lines at fixed values, such as a frame-time budget.
		std::span<const PlotLine> referenceLines;
	};

	inline void Plot(CStr a_id, std::span<const float> a_samples, const PlotOptions& a_options = {})
	{
		detail::SmallArray<DMUI_PlotReferenceLine, 8> lines{ a_options.referenceLines.size() };
		for (size_t i = 0; i < lines.size(); ++i)
		{
			lines[i] = detail::Sized<DMUI_PlotReferenceLine>();
			lines[i].value = a_options.referenceLines[i].value;
			lines[i].color = a_options.referenceLines[i].color;
		}
		auto native = detail::Sized<DMUI_PlotDescriptor>();
		native.samples = a_samples.data();
		native.sampleCount = static_cast<uint32_t>(a_samples.size());
		native.sampleOffset = a_options.sampleOffset;
		native.minimum = a_options.min;
		native.maximum = a_options.max;
		native.heightUnits = a_options.heightUnits;
		native.overlayText = a_options.overlayText.c_str();
		native.tone = static_cast<DMUI_Tone>(a_options.tone);
		native.referenceLines = lines.data();
		native.referenceLineCount = static_cast<uint32_t>(lines.size());
		detail::Record(checked::Plot(a_id.c_str(), &native), "plot");
	}

	inline void Separator() noexcept
	{
		detail::Record(checked::Separator(), "separator");
	}

	inline void Spacing() noexcept
	{
		detail::Record(checked::Spacing(), "spacing");
	}

	struct Link
	{
		CStr label;
		ExternalOpen open;
		CStr icon;
		// Empty shows the target.
		CStr tooltip;
		// Copy the target to the clipboard instead of opening it.
		bool copy{};
		bool enabled{ true };
	};

	// Buttons that share the width.
	inline void LinkRow(CStr a_id, std::span<const Link> a_links)
	{
		detail::SmallArray<DMUI_ExternalOpenDescriptor, 8> targets{ a_links.size() };
		detail::SmallArray<DMUI_LinkDescriptor, 8> natives{ a_links.size() };
		for (size_t i = 0; i < a_links.size(); ++i)
		{
			targets[i] = dmui::detail::Native(a_links[i].open);
			natives[i] = detail::Sized<DMUI_LinkDescriptor>();
			natives[i].label = a_links[i].label.c_str();
			natives[i].tooltip = a_links[i].tooltip.c_str();
			natives[i].icon = a_links[i].icon.c_str();
			natives[i].external = &targets[i];
			natives[i].action = a_links[i].copy ? DMUI_LINK_ACTION_COPY_TARGET : DMUI_LINK_ACTION_OPEN_EXTERNAL;
			natives[i].enabled = a_links[i].enabled ? 1u : 0u;
		}
		detail::Record(checked::LinkRow(a_id.c_str(), natives.data(), static_cast<uint32_t>(natives.size())), "linkRow");
	}

	struct FaqEntry
	{
		// The host keeps the entry's open state by this.
		CStr id;
		CStr question;
		CStr answer;
	};

	inline void Faq(CStr a_id, std::span<const FaqEntry> a_entries)
	{
		detail::SmallArray<DMUI_FaqEntry, 16> natives{ a_entries.size() };
		for (size_t i = 0; i < a_entries.size(); ++i)
		{
			natives[i] = detail::Sized<DMUI_FaqEntry>();
			natives[i].id = a_entries[i].id.c_str();
			natives[i].question = a_entries[i].question.c_str();
			natives[i].answer = a_entries[i].answer.c_str();
		}
		detail::Record(checked::Faq(a_id.c_str(), natives.data(), static_cast<uint32_t>(natives.size())), "faq");
	}

	struct CanvasOptions
	{
		float heightUnits{ 4.0f };
		// Takes keyboard and controller focus like a control.
		bool focusable{};
	};

	// The box a canvas reserved, in screen pixels, and the input on it.
	struct CanvasArea
	{
		Vec2 min{};
		Vec2 max{};
		// Valid while hovered or held.
		Vec2 pointer{};
		bool hovered{};
		bool pressed{};
		bool held{};
		bool focused{};

		[[nodiscard]] constexpr float Width() const noexcept { return max.x - min.x; }
		[[nodiscard]] constexpr float Height() const noexcept { return max.y - min.y; }
		// The point a fraction of the way across and down the box.
		[[nodiscard]] constexpr Vec2 At(float a_x, float a_y) const noexcept
		{
			return { min.x + Width() * a_x, min.y + Height() * a_y };
		}
		// How far across the box a screen x is, clamped to 0..1.
		[[nodiscard]] constexpr float FractionX(float a_x) const noexcept
		{
			const auto fraction = Width() > 0.0f ? (a_x - min.x) / Width() : 0.0f;
			return fraction < 0.0f ? 0.0f : fraction > 1.0f ? 1.0f : fraction;
		}
		[[nodiscard]] constexpr float FractionY(float a_y) const noexcept
		{
			const auto fraction = Height() > 0.0f ? (a_y - min.y) / Height() : 0.0f;
			return fraction < 0.0f ? 0.0f : fraction > 1.0f ? 1.0f : fraction;
		}
	};

	// Reserves a box as wide as the cell; draw into it with ui::Draw (Draw.h).
	inline CanvasArea Canvas(CStr a_id, const CanvasOptions& a_options = {}) noexcept
	{
		auto native = detail::Sized<DMUI_CanvasDescriptor>();
		native.id = a_id.c_str();
		native.heightUnits = a_options.heightUnits;
		native.flags = a_options.focusable ? DMUI_CANVAS_FOCUSABLE : 0u;
		auto result = detail::Sized<DMUI_CanvasResult>();
		detail::Record(checked::Canvas(&native, &result), "canvas");
		return { result.min, result.max, result.pointer, result.hovered != 0, result.pressed != 0,
			result.held != 0, result.focused != 0 };
	}

	// ---- Small services ----

	// Whether the last piece drawn is hovered.
	[[nodiscard]] inline bool IsHovered() noexcept
	{
		uint32_t hovered{};
		detail::Record(checked::IsHovered(nullptr, &hovered), "isHovered");
		return hovered != 0;
	}

	// Makes the last piece drawn the one focused when its window opens.
	inline void SetDefaultFocus() noexcept
	{
		detail::Record(checked::SetDefaultFocus(), "setDefaultFocus");
	}

	struct ShortcutOptions
	{
		// Keeps reporting while the chord is held.
		bool repeat{};
	};

	// True on the frame a_chord, such as "Ctrl+L", is pressed on this page.
	[[nodiscard]] inline bool Shortcut(CStr a_chord, const ShortcutOptions& a_options = {}) noexcept
	{
		uint32_t pressed{};
		detail::Record(
			checked::Shortcut(a_chord.c_str(),
				a_options.repeat ? DMUI_UI_SHORTCUT_FLAGS_REPEAT : DMUI_UI_SHORTCUT_FLAGS_NONE, &pressed),
			"shortcut");
		return pressed != 0;
	}

	inline void SetClipboardText(std::string_view a_text) noexcept
	{
		detail::Record(checked::SetClipboardText(a_text.empty() ? "" : a_text.data(), a_text.size()), "setClipboardText");
	}

	// ---- Questions ----

	// Each returns the C struct, with structSize filled in.
	using StyleMetrics = DMUI_StyleMetrics;
	using ThemeTokens = DMUI_ThemeTokens;
	using PointerState = DMUI_PointerState;
	using TimeInfo = DMUI_TimeInfo;

	// Pixel sizes of the current style, for drawing.
	[[nodiscard]] inline StyleMetrics Metrics() noexcept
	{
		auto metrics = detail::Sized<DMUI_StyleMetrics>();
		detail::Record(checked::GetStyleMetrics(&metrics), "getStyleMetrics");
		return metrics;
	}

	// The active theme's colors, packed 0xRRGGBBAA, for drawing.
	[[nodiscard]] inline ThemeTokens Theme() noexcept
	{
		auto tokens = detail::Sized<DMUI_ThemeTokens>();
		detail::Record(checked::GetThemeTokens(&tokens), "getThemeTokens");
		return tokens;
	}

	// All zero unless this page holds overlay focus; a canvas reports its own
	// pointer.
	[[nodiscard]] inline PointerState Pointer() noexcept
	{
		auto state = detail::Sized<DMUI_PointerState>();
		detail::Record(checked::GetPointerState(&state), "getPointerState");
		return state;
	}

	// The host's frame clock, for animation.
	[[nodiscard]] inline TimeInfo Time() noexcept
	{
		auto time = detail::Sized<DMUI_TimeInfo>();
		detail::Record(checked::GetTime(&time), "getTime");
		return time;
	}

	// Pixels, in the current font. A wrap width of zero does not wrap.
	[[nodiscard]] inline Vec2 MeasureText(std::string_view a_text, float a_wrapWidth = 0.0f) noexcept
	{
		Vec2 size{};
		detail::Record(checked::MeasureText(a_text.empty() ? "" : a_text.data(), a_text.size(), a_wrapWidth, &size), "measureText");
		return size;
	}
}
