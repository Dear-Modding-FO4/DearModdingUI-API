#pragma once

#include <DearModdingUI/TextInput.h>
#include <DearModdingUI/UI.h>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <memory>
#include <variant>

// Declared fields: the settings of one struct, written once as a list.
//
//   struct Weather { bool fog = true; float fogDistance = 40.0f; };
//
//   inline const dmui::Fields<Weather> kWeatherFields{
//       dmui::Section{ "fog", "Fog" },
//       dmui::Bool{ "fog", &Weather::fog, { .label = "Volumetric fog" } },
//       dmui::Number{ "fogDistance", &Weather::fogDistance,
//           { .label = "Fog distance", .min = 0, .max = 100,
//             .enabledIf = &Weather::fog } },
//   };
//
// - The list describes the type and holds no values. A page passes the object:
//   kWeatherFields.PlaceAll(g_weather) draws every row under its sections, and
//   kWeatherFields.Place(g_weather, &Weather::fog) draws one.
// - The host draws the whole row: label, control, changed mark, and Reset.
// - A field's default is that member of a fresh Weather{}.
// - Field ids are unique within the mod. Search and saved text key on them.
// - Give the list to Client::AddPage so search finds its fields before the page
//   was ever opened. Keep it alive as long as the client; it is not copyable.
// - Options are written in the order they are declared here.
// - A value that is not a member of T takes dmui::Bind(get, set, default) in
//   the member's place, and is placed by id.
// - A list can also be built at run time: construct it empty, then Add.

namespace dmui
{
	// True or false for one object: a bool member of T, or a function of
	// const T&.
	template <class T>
	class Condition
	{
	public:
		Condition() noexcept = default;
		// A member or function that yields anything but bool does not compile.
		template <class Test>
			requires std::same_as<std::remove_cvref_t<std::invoke_result_t<const Test&, const T&>>, bool>
		Condition(Test a_test) :
			m_test(std::move(a_test)) {}

		// False for a condition that was never given.
		[[nodiscard]] explicit operator bool() const noexcept { return static_cast<bool>(m_test); }
		[[nodiscard]] bool operator()(const T& a_object) const { return m_test(a_object); }

	private:
		std::function<bool(const T&)> m_test;
	};

	// A value reached through functions instead of a member; see Bind.
	template <class T, class V>
	struct Binding
	{
		std::function<V(const T&)> get;
		std::function<void(T&, const V&)> set;
		V defaultValue{};
	};

	// For a field whose value lives outside T, such as a game setting. T is
	// named and V comes from a_default, which is what Reset writes:
	//   dmui::Bind<Game>(GetTimescale, SetTimescale, 20.0f)
	template <class T, class V>
	[[nodiscard]] Binding<T, V> Bind(
		std::type_identity_t<std::function<V(const T&)>> a_get,
		std::type_identity_t<std::function<void(T&, const V&)>> a_set,
		V a_default)
	{
		return { std::move(a_get), std::move(a_set), std::move(a_default) };
	}

	namespace detail
	{
		// Where a field's value is: a member of T, or a Binding.
		template <class T, class V>
		class Access
		{
		public:
			Access(V T::* a_member) noexcept :
				m_member(a_member) {}
			Access(Binding<T, V> a_binding) :
				m_binding(std::move(a_binding)) {}

			[[nodiscard]] V Get(const T& a_object) const { return m_member ? a_object.*m_member : m_binding.get(a_object); }
			void Set(T& a_object, const V& a_value) const
			{
				if (m_member)
					a_object.*m_member = a_value;
				else
					m_binding.set(a_object, a_value);
			}
			// A member's default is that member of a_defaults.
			[[nodiscard]] V Default(const T& a_defaults) const { return m_member ? a_defaults.*m_member : m_binding.defaultValue; }
			// Null for a binding.
			[[nodiscard]] V T::* Member() const noexcept { return m_member; }

		private:
			V T::* m_member{};
			Binding<T, V> m_binding;
		};
	}

	// Starts a section holding the fields after it, up to the next Section.
	struct Section
	{
		CStr id;
		CStr title;
		// Empty lets the host pick one from the title; "none" draws none.
		CStr icon;
		bool collapsible{};
		// Starts closed; the host remembers the player's choice after that.
		bool collapsed{};
	};

	// A line of wrapped text at this point of the list.
	struct Note
	{
		CStr text;
		ui::Tone tone{ ui::Tone::kMuted };
	};

	template <class T>
	struct BoolOptions
	{
		CStr label;
		// The row's tooltip.
		CStr help;
		// Shows the restart badge beside the label.
		bool restartRequired{};
		// The row is greyed out while this is false.
		Condition<T> enabledIf;
		// The row is left out while this is false.
		Condition<T> visibleIf;
		// Matched by search and never shown.
		CStr searchWords;
	};

	// The members shared with ui::NumericOptions mean the same.
	template <class T, detail::Scalar V>
	struct NumberOptions
	{
		CStr label;
		CStr help;
		ui::Bound<V> min;
		ui::Bound<V> max;
		ui::Bound<V> step;
		V stepOrigin{};
		CStr format;
		CStr unit;
		ui::NumericStyle style{ ui::NumericStyle::kAuto };
		bool clamp{};
		bool logarithmic{};
		float dragSpeed{};
		// Limits on every value: typed, dragged, or restored. min and max are
		// only how far the control reaches.
		ui::Bound<V> acceptedMin;
		ui::Bound<V> acceptedMax;
		bool restartRequired{};
		Condition<T> enabledIf;
		Condition<T> visibleIf;
		CStr searchWords;
	};

	template <class T, class V>
	struct ChoiceOptions
	{
		CStr label;
		CStr help;
		// What can be picked, and the value each stores in the member.
		View<ui::ChoiceOption<V>> options;
		ui::ChoiceStyle style{ ui::ChoiceStyle::kDropdown };
		// Shown when the member holds none of the options' values.
		CStr unmatchedLabel;
		bool restartRequired{};
		Condition<T> enabledIf;
		Condition<T> visibleIf;
		CStr searchWords;
	};

	template <class T>
	struct ColorOptions
	{
		CStr label;
		CStr help;
		// Edit the alpha byte too; without it alpha passes through unchanged.
		bool alpha{};
		// Swatches under the edit, at most 64.
		View<ui::ColorPreset> presets;
		CStr presetsLabel;
		bool restartRequired{};
		Condition<T> enabledIf;
		Condition<T> visibleIf;
		CStr searchWords;
	};

	// The members shared with ui::VectorOptions mean the same.
	template <class T, detail::Scalar V>
	struct VectorOptions
	{
		CStr label;
		CStr help;
		ui::Bound<V> min;
		ui::Bound<V> max;
		ui::Bound<V> step;
		V stepOrigin{};
		CStr format;
		CStr unit;
		bool clamp{};
		// As NumberOptions, for every component.
		ui::Bound<V> acceptedMin;
		ui::Bound<V> acceptedMax;
		bool restartRequired{};
		Condition<T> enabledIf;
		Condition<T> visibleIf;
		CStr searchWords;
	};

	template <class T>
	struct KeyOptions
	{
		CStr label;
		CStr help;
		// Capture a controller chord instead of keyboard and mouse.
		bool gamepad{};
		// Adds an unbind button while bound.
		bool allowClear{};
		bool restartRequired{};
		Condition<T> enabledIf;
		Condition<T> visibleIf;
		CStr searchWords;
	};

	template <class T>
	struct TextOptions
	{
		CStr label;
		CStr help;
		// Shown while the input is empty. Single line only.
		CStr hint;
		// Limit on the text, in bytes; zero is unlimited.
		uint32_t maxBytes{};
		// More than one makes a multi-line input.
		uint32_t lines{};
		bool restartRequired{};
		Condition<T> enabledIf;
		Condition<T> visibleIf;
		CStr searchWords;
	};

	// ---- The entries of a list ----
	//
	// Each takes the field's id, the member it edits (or a Bind), then
	// options. T and the member's type are deduced:
	// dmui::Bool{ "fog", &Weather::fog }.

	// A checkbox.
	template <class T>
	struct Bool
	{
		Bool(CStr a_id, bool T::* a_member, BoolOptions<T> a_options = {}) :
			id(a_id), access(a_member), options(std::move(a_options)) {}
		Bool(CStr a_id, Binding<T, bool> a_binding, BoolOptions<T> a_options = {}) :
			id(a_id), access(std::move(a_binding)), options(std::move(a_options)) {}

		CStr id;
		detail::Access<T, bool> access;
		BoolOptions<T> options;
	};

	// A slider, drag, or typed input for one number.
	template <class T, detail::Scalar V>
	struct Number
	{
		Number(CStr a_id, V T::* a_member, NumberOptions<T, V> a_options = {}) :
			id(a_id), access(a_member), options(std::move(a_options)) {}
		Number(CStr a_id, Binding<T, V> a_binding, NumberOptions<T, V> a_options = {}) :
			id(a_id), access(std::move(a_binding)), options(std::move(a_options)) {}

		CStr id;
		detail::Access<T, V> access;
		NumberOptions<T, V> options;
	};

	// One of several options; the member holds the picked option's value.
	template <class T, class V>
	struct Choice
	{
		Choice(CStr a_id, V T::* a_member, ChoiceOptions<T, V> a_options) :
			id(a_id), access(a_member), options(std::move(a_options)) {}
		Choice(CStr a_id, Binding<T, V> a_binding, ChoiceOptions<T, V> a_options) :
			id(a_id), access(std::move(a_binding)), options(std::move(a_options)) {}

		CStr id;
		detail::Access<T, V> access;
		ChoiceOptions<T, V> options;
	};

	// A color packed 0xRRGGBBAA.
	template <class T>
	struct Color
	{
		Color(CStr a_id, uint32_t T::* a_member, ColorOptions<T> a_options = {}) :
			id(a_id), access(a_member), options(std::move(a_options)) {}
		Color(CStr a_id, Binding<T, uint32_t> a_binding, ColorOptions<T> a_options = {}) :
			id(a_id), access(std::move(a_binding)), options(std::move(a_options)) {}

		CStr id;
		detail::Access<T, uint32_t> access;
		ColorOptions<T> options;
	};

	// Two to four numbers of one type.
	template <class T, detail::Scalar V, size_t N>
		requires(N >= 2 && N <= 4)
	struct Vector
	{
		Vector(CStr a_id, std::array<V, N> T::* a_member, VectorOptions<T, V> a_options = {}) :
			id(a_id), access(a_member), options(std::move(a_options)) {}
		Vector(CStr a_id, Binding<T, std::array<V, N>> a_binding, VectorOptions<T, V> a_options = {}) :
			id(a_id), access(std::move(a_binding)), options(std::move(a_options)) {}

		CStr id;
		detail::Access<T, std::array<V, N>> access;
		VectorOptions<T, V> options;
	};

	// A key binding as chord text such as "Ctrl+F5"; empty is unbound.
	template <class T>
	struct Key
	{
		Key(CStr a_id, std::string T::* a_member, KeyOptions<T> a_options = {}) :
			id(a_id), access(a_member), options(std::move(a_options)) {}
		Key(CStr a_id, Binding<T, std::string> a_binding, KeyOptions<T> a_options = {}) :
			id(a_id), access(std::move(a_binding)), options(std::move(a_options)) {}

		CStr id;
		detail::Access<T, std::string> access;
		KeyOptions<T> options;
	};

	// A text input. The member is a TextInputValue, and has no Bind form.
	template <class T>
	struct Text
	{
		Text(CStr a_id, TextInputValue T::* a_member, TextOptions<T> a_options = {}) :
			id(a_id), member(a_member), options(std::move(a_options)) {}

		CStr id;
		TextInputValue T::* member;
		TextOptions<T> options;
	};

	// A message shown with one placement of a field. Empty text shows none.
	struct FieldFeedback
	{
		Severity severity{ Severity::kInfo };
		CStr message;
	};

	// Overrides for one placement, for this frame.
	struct PlaceOptions
	{
		// Empty keeps the declared label.
		CStr label;
		// For a cell whose label is a table header.
		bool noLabel{};
		// Draws the row inert, with no changed mark and no Reset.
		bool unavailable{};
		FieldFeedback feedback;
		// A ui::NumericStyle for a Number or a ui::ChoiceStyle for a Choice.
		// A style the field's kind does not have fails the page.
		std::variant<std::monostate, ui::NumericStyle, ui::ChoiceStyle> style;
	};

	namespace detail
	{
		[[nodiscard]] inline std::string Owned(CStr a_text)
		{
			return a_text.c_str() ? std::string{ a_text.c_str() } : std::string{};
		}

		[[nodiscard]] inline const char* OrNull(const std::string& a_text) noexcept
		{
			return a_text.empty() ? nullptr : a_text.c_str();
		}

		[[nodiscard]] constexpr std::string_view Trimmed(std::string_view a_text) noexcept
		{
			constexpr std::string_view blank{ " \t\r" };
			const auto first = a_text.find_first_not_of(blank);
			if (first == std::string_view::npos)
				return {};
			return a_text.substr(first, a_text.find_last_not_of(blank) - first + 1);
		}

		// ---- A value as one line of text, for Snapshot and Restore ----

		inline void ToText(bool a_value, std::string& a_out)
		{
			a_out += a_value ? "true" : "false";
		}

		// The shortest text that reads back as the same number.
		template <Scalar V>
		void ToText(V a_value, std::string& a_out)
		{
			char buffer[64];
			const auto end = std::to_chars(buffer, buffer + sizeof(buffer), a_value).ptr;
			a_out.append(buffer, end);
		}

		// An enum is its number, so renaming an option keeps saved values.
		template <class E>
			requires std::is_enum_v<E>
		void ToText(E a_value, std::string& a_out)
		{
			ToText(static_cast<std::underlying_type_t<E>>(a_value), a_out);
		}

		inline void ToText(const std::string& a_value, std::string& a_out)
		{
			a_out += a_value;
		}

		template <Scalar V, size_t N>
		void ToText(const std::array<V, N>& a_value, std::string& a_out)
		{
			for (size_t i = 0; i < N; ++i)
			{
				if (i != 0)
					a_out += ", ";
				ToText(a_value[i], a_out);
			}
		}

		// Each FromText leaves a_value alone unless the whole text is a value.
		[[nodiscard]] inline bool FromText(std::string_view a_text, bool& a_value) noexcept
		{
			if (a_text != "true" && a_text != "false" && a_text != "1" && a_text != "0")
				return false;
			a_value = a_text == "true" || a_text == "1";
			return true;
		}

		template <Scalar V>
		[[nodiscard]] bool FromText(std::string_view a_text, V& a_value) noexcept
		{
			V parsed{};
			const auto* const end = a_text.data() + a_text.size();
			const auto result = std::from_chars(a_text.data(), end, parsed);
			if (result.ec != std::errc{} || result.ptr != end)
				return false;
			if constexpr (std::floating_point<V>)
			{
				if (!std::isfinite(parsed))
					return false;
			}
			a_value = parsed;
			return true;
		}

		template <class E>
			requires std::is_enum_v<E>
		[[nodiscard]] bool FromText(std::string_view a_text, E& a_value) noexcept
		{
			std::underlying_type_t<E> number{};
			if (!FromText(a_text, number))
				return false;
			a_value = static_cast<E>(number);
			return true;
		}

		[[nodiscard]] inline bool FromText(std::string_view a_text, std::string& a_value)
		{
			a_value.assign(a_text);
			return true;
		}

		template <Scalar V, size_t N>
		[[nodiscard]] bool FromText(std::string_view a_text, std::array<V, N>& a_value) noexcept
		{
			std::array<V, N> parsed{};
			for (size_t i = 0; i < N; ++i)
			{
				const auto comma = a_text.find(',');
				if ((comma == std::string_view::npos) != (i + 1 == N))
					return false;
				if (!FromText(Trimmed(a_text.substr(0, comma)), parsed[i]))
					return false;
				if (comma != std::string_view::npos)
					a_text.remove_prefix(comma + 1);
			}
			a_value = parsed;
			return true;
		}

		template <class V>
		concept TextValue = requires(const V& a_value, V& a_parsed, std::string& a_out, std::string_view a_text) {
			ToText(a_value, a_out);
			{ FromText(a_text, a_parsed) } -> std::same_as<bool>;
		};

		// The bounds a restored number is held to.
		template <Scalar V>
		struct Limits
		{
			template <class Options>
			explicit Limits(const Options& a_options) noexcept
			{
				if (a_options.acceptedMin.set)
					low = a_options.acceptedMin.value;
				if (a_options.acceptedMax.set)
					high = a_options.acceptedMax.value;
				if (a_options.clamp && a_options.min.set)
					low = low ? (std::max)(*low, a_options.min.value) : a_options.min.value;
				if (a_options.clamp && a_options.max.set)
					high = high ? (std::min)(*high, a_options.max.value) : a_options.max.value;
			}

			[[nodiscard]] V Apply(V a_value) const noexcept
			{
				if (low && a_value < *low)
					return *low;
				if (high && a_value > *high)
					return *high;
				return a_value;
			}

			std::optional<V> low;
			std::optional<V> high;
		};

		struct SectionItem
		{
			explicit SectionItem(const Section& a_section) :
				id(Owned(a_section.id)),
				title(Owned(a_section.title)),
				icon(Owned(a_section.icon)),
				collapsible(a_section.collapsible),
				collapsed(a_section.collapsed)
			{
				native.id = id.c_str();
				native.title = title.c_str();
			}

			std::string id;
			std::string title;
			std::string icon;
			bool collapsible;
			bool collapsed;
			// Points at the strings above, so this is never moved.
			DMUI_FieldSection native{ Sized<DMUI_FieldSection>() };
		};

		// One declared field of T. It owns everything its descriptor points
		// at, so it is never moved after it is built.
		template <class T>
		class DeclaredField
		{
		public:
			virtual ~DeclaredField() = default;
			DeclaredField(const DeclaredField&) = delete;
			DeclaredField& operator=(const DeclaredField&) = delete;

			// The kind's descriptor, holding the default value.
			[[nodiscard]] virtual const void* Descriptor() const noexcept = 0;
			// Calls field() for a_object's value and writes an edit back. May
			// point a_native.descriptor at a styled copy for the call.
			[[nodiscard]] virtual DMUI_Result Send(T& a_object, const PlaceOptions& a_options,
				DMUI_FieldOptions& a_native, DMUI_FieldResult& a_result) const = 0;
			virtual void Reset(T& a_object, const T& a_defaults) const = 0;
			virtual void Write(const T& a_object, std::string& a_out) const = 0;
			virtual void Read(T& a_object, std::string_view a_text) const = 0;

			DMUI_FieldKind kind;
			std::string id;
			std::string label;
			std::string help;
			std::string searchWords;
			bool restartRequired;
			Condition<T> enabledIf;
			Condition<T> visibleIf;
			// Where the member sits in T, which is how Place finds it by
			// member. SIZE_MAX for a field that has none.
			size_t offset{ SIZE_MAX };
			const DMUI_FieldSection* section{};
			// TEXT only.
			const char* defaultText{};
			DMUI_FieldDeclarationFlags acceptedFlags{};
			DMUI_NumericValue acceptedMinimum{};
			DMUI_NumericValue acceptedMaximum{};

		protected:
			template <class Options>
			DeclaredField(DMUI_FieldKind a_kind, CStr a_id, const Options& a_options) :
				kind(a_kind),
				id(Owned(a_id)),
				label(Owned(a_options.label)),
				help(Owned(a_options.help)),
				searchWords(Owned(a_options.searchWords)),
				restartRequired(a_options.restartRequired),
				enabledIf(a_options.enabledIf),
				visibleIf(a_options.visibleIf)
			{}

			template <Scalar V, class Options>
			void Accept(const Options& a_options) noexcept
			{
				if (a_options.acceptedMin.set)
				{
					acceptedFlags |= DMUI_FIELD_DECLARATION_HAS_ACCEPTED_MINIMUM;
					acceptedMinimum = ui::detail::ToNumeric<V>(a_options.acceptedMin.value);
				}
				if (a_options.acceptedMax.set)
				{
					acceptedFlags |= DMUI_FIELD_DECLARATION_HAS_ACCEPTED_MAXIMUM;
					acceptedMaximum = ui::detail::ToNumeric<V>(a_options.acceptedMax.value);
				}
			}
		};

		// A field with a value of type V, read and written through its Access.
		template <class T, TextValue V>
		class ValueField : public DeclaredField<T>
		{
		public:
			void Reset(T& a_object, const T& a_defaults) const override { access.Set(a_object, access.Default(a_defaults)); }
			void Write(const T& a_object, std::string& a_out) const override { ToText(access.Get(a_object), a_out); }
			// Text that is not a value changes nothing.
			void Read(T& a_object, std::string_view a_text) const override
			{
				if (V parsed{}; FromText(a_text, parsed))
					access.Set(a_object, parsed);
			}

			Access<T, V> access;

		protected:
			template <class Options>
			ValueField(DMUI_FieldKind a_kind, CStr a_id, Access<T, V> a_access, const Options& a_options) :
				DeclaredField<T>(a_kind, a_id, a_options), access(std::move(a_access))
			{}

			// Sends a value the host edits as V itself.
			[[nodiscard]] DMUI_Result SendValue(T& a_object, DMUI_FieldOptions& a_native, DMUI_FieldResult& a_result) const
			{
				auto value = access.Get(a_object);
				const auto result = ui::checked::Field(this->id.c_str(), &value, sizeof(V), &a_native, &a_result);
				if (a_result.changed != 0)
					access.Set(a_object, value);
				return result;
			}
		};

		[[nodiscard]] inline bool Unstyled(const PlaceOptions& a_options) noexcept
		{
			return std::holds_alternative<std::monostate>(a_options.style);
		}

		template <class T>
		class ToggleField final : public ValueField<T, bool>
		{
		public:
			ToggleField(const Bool<T>& a_entry, const T& a_defaults) :
				ValueField<T, bool>(DMUI_FIELD_KIND_TOGGLE, a_entry.id, a_entry.access, a_entry.options)
			{
				m_native.id = this->id.c_str();
				m_native.value = a_entry.access.Default(a_defaults) ? 1u : 0u;
			}

			const void* Descriptor() const noexcept override { return &m_native; }

			DMUI_Result Send(T& a_object, const PlaceOptions& a_options,
				DMUI_FieldOptions& a_native, DMUI_FieldResult& a_result) const override
			{
				if (!Unstyled(a_options))
					return DMUI_RESULT_INVALID_ARGUMENT;
				uint32_t value = this->access.Get(a_object) ? 1u : 0u;
				const auto result = ui::checked::Field(this->id.c_str(), &value, sizeof(value), &a_native, &a_result);
				if (a_result.changed != 0)
					this->access.Set(a_object, value != 0);
				return result;
			}

		private:
			DMUI_ToggleDescriptor m_native{ Sized<DMUI_ToggleDescriptor>() };
		};

		template <class T, Scalar V>
		class NumberField final : public ValueField<T, V>
		{
		public:
			NumberField(const Number<T, V>& a_entry, const T& a_defaults) :
				ValueField<T, V>(DMUI_FIELD_KIND_NUMERIC, a_entry.id, a_entry.access, a_entry.options),
				m_format(Owned(a_entry.options.format)),
				m_unit(Owned(a_entry.options.unit)),
				m_limits(a_entry.options),
				m_native(ui::detail::NativeNumeric(nullptr, a_entry.access.Default(a_defaults), a_entry.options))
			{
				m_native.id = this->id.c_str();
				m_native.format = OrNull(m_format);
				m_native.unit = OrNull(m_unit);
				this->template Accept<V>(a_entry.options);
			}

			const void* Descriptor() const noexcept override { return &m_native; }

			DMUI_Result Send(T& a_object, const PlaceOptions& a_options,
				DMUI_FieldOptions& a_native, DMUI_FieldResult& a_result) const override
			{
				auto styled = m_native;
				if (const auto* const style = std::get_if<ui::NumericStyle>(&a_options.style))
				{
					constexpr auto bounds = DMUI_NUMERIC_HAS_MINIMUM | DMUI_NUMERIC_HAS_MAXIMUM;
					styled.presentation = ui::detail::Presentation(*style, (m_native.flags & bounds) == bounds);
					a_native.descriptor = &styled;
				}
				else if (!Unstyled(a_options))
					return DMUI_RESULT_INVALID_ARGUMENT;
				return this->SendValue(a_object, a_native, a_result);
			}

			void Read(T& a_object, std::string_view a_text) const override
			{
				if (V parsed{}; FromText(a_text, parsed))
					this->access.Set(a_object, m_limits.Apply(parsed));
			}

		private:
			std::string m_format;
			std::string m_unit;
			Limits<V> m_limits;
			DMUI_NumericDescriptor m_native;
		};

		template <class T, class V>
			requires TextValue<V> && std::equality_comparable<V>
		class ChoiceField final : public ValueField<T, V>
		{
		public:
			ChoiceField(const Choice<T, V>& a_entry, const T& a_defaults) :
				ValueField<T, V>(DMUI_FIELD_KIND_CHOICE, a_entry.id, a_entry.access, a_entry.options),
				m_unmatchedLabel(Owned(a_entry.options.unmatchedLabel))
			{
				const auto count = a_entry.options.options.size();
				m_values.reserve(count);
				m_labels.reserve(count);
				m_tooltips.reserve(count);
				m_options.reserve(count);
				for (const auto& option : a_entry.options.options)
				{
					m_values.push_back(option.value);
					m_labels.push_back(Owned(option.label));
					m_tooltips.push_back(Owned(option.tooltip));
					auto native = ui::detail::Native(option);
					native.label = m_labels.back().c_str();
					native.tooltip = OrNull(m_tooltips.back());
					m_options.push_back(native);
				}
				m_native.id = this->id.c_str();
				m_native.options = m_options.data();
				m_native.optionCount = static_cast<uint32_t>(m_options.size());
				m_native.unmatchedLabel = OrNull(m_unmatchedLabel);
				m_native.selected = IndexOf(a_entry.access.Default(a_defaults));
				m_native.presentation = static_cast<DMUI_ChoicePresentation>(a_entry.options.style);
			}

			const void* Descriptor() const noexcept override { return &m_native; }

			DMUI_Result Send(T& a_object, const PlaceOptions& a_options,
				DMUI_FieldOptions& a_native, DMUI_FieldResult& a_result) const override
			{
				auto styled = m_native;
				if (const auto* const style = std::get_if<ui::ChoiceStyle>(&a_options.style))
				{
					styled.presentation = static_cast<DMUI_ChoicePresentation>(*style);
					a_native.descriptor = &styled;
				}
				else if (!Unstyled(a_options))
					return DMUI_RESULT_INVALID_ARGUMENT;
				auto selected = IndexOf(this->access.Get(a_object));
				const auto result = ui::checked::Field(this->id.c_str(), &selected, sizeof(selected), &a_native, &a_result);
				if (a_result.changed == 0)
					return result;
				if (selected >= 0 && static_cast<size_t>(selected) < m_values.size())
					this->access.Set(a_object, m_values[static_cast<size_t>(selected)]);
				else
					a_result.changed = a_result.completed = a_result.reset = 0;
				return result;
			}

			// A value that is not an option is not restored.
			void Read(T& a_object, std::string_view a_text) const override
			{
				if (V parsed{}; FromText(a_text, parsed) && IndexOf(parsed) >= 0)
					this->access.Set(a_object, parsed);
			}

		private:
			[[nodiscard]] int32_t IndexOf(const V& a_value) const
			{
				const auto found = std::find(m_values.begin(), m_values.end(), a_value);
				return found == m_values.end() ? -1 : static_cast<int32_t>(found - m_values.begin());
			}

			std::vector<V> m_values;
			std::vector<std::string> m_labels;
			std::vector<std::string> m_tooltips;
			std::vector<DMUI_ChoiceOption> m_options;
			std::string m_unmatchedLabel;
			DMUI_ChoiceDescriptor m_native{ Sized<DMUI_ChoiceDescriptor>() };
		};

		template <class T>
		class ColorField final : public ValueField<T, uint32_t>
		{
		public:
			ColorField(const Color<T>& a_entry, const T& a_defaults) :
				ValueField<T, uint32_t>(DMUI_FIELD_KIND_COLOR, a_entry.id, a_entry.access, a_entry.options),
				m_presetsLabel(Owned(a_entry.options.presetsLabel))
			{
				const auto count = a_entry.options.presets.size();
				m_names.reserve(count);
				m_tooltips.reserve(count);
				m_presets.reserve(count);
				for (const auto& preset : a_entry.options.presets)
				{
					m_names.push_back(Owned(preset.name));
					m_tooltips.push_back(Owned(preset.tooltip));
					auto native = ui::detail::Native(preset);
					native.name = m_names.back().c_str();
					native.tooltip = OrNull(m_tooltips.back());
					m_presets.push_back(native);
				}
				m_native.id = this->id.c_str();
				m_native.presets = m_presets.data();
				m_native.presetCount = static_cast<uint32_t>(m_presets.size());
				m_native.presetsLabel = OrNull(m_presetsLabel);
				m_native.rgba = a_entry.access.Default(a_defaults);
				m_native.flags = a_entry.options.alpha ? DMUI_COLOR_EDIT_ALPHA : 0u;
			}

			const void* Descriptor() const noexcept override { return &m_native; }

			DMUI_Result Send(T& a_object, const PlaceOptions& a_options,
				DMUI_FieldOptions& a_native, DMUI_FieldResult& a_result) const override
			{
				if (!Unstyled(a_options))
					return DMUI_RESULT_INVALID_ARGUMENT;
				return this->SendValue(a_object, a_native, a_result);
			}

			// Written #RRGGBBAA, which is how a person reads a color.
			void Write(const T& a_object, std::string& a_out) const override
			{
				char buffer[16];
				const auto length = std::snprintf(buffer, sizeof(buffer), "#%08X", this->access.Get(a_object));
				a_out.append(buffer, static_cast<size_t>(length));
			}

			void Read(T& a_object, std::string_view a_text) const override
			{
				if (a_text.starts_with('#'))
					a_text.remove_prefix(1);
				uint32_t parsed{};
				const auto* const end = a_text.data() + a_text.size();
				const auto result = std::from_chars(a_text.data(), end, parsed, 16);
				if (a_text.size() == 8 && result.ec == std::errc{} && result.ptr == end)
					this->access.Set(a_object, parsed);
			}

		private:
			std::vector<std::string> m_names;
			std::vector<std::string> m_tooltips;
			std::vector<DMUI_ColorPreset> m_presets;
			std::string m_presetsLabel;
			DMUI_ColorEditDescriptor m_native{ Sized<DMUI_ColorEditDescriptor>() };
		};

		template <class T, Scalar V, size_t N>
		class VectorField final : public ValueField<T, std::array<V, N>>
		{
		public:
			VectorField(const Vector<T, V, N>& a_entry, const T& a_defaults) :
				ValueField<T, std::array<V, N>>(DMUI_FIELD_KIND_VECTOR, a_entry.id, a_entry.access, a_entry.options),
				m_format(Owned(a_entry.options.format)),
				m_unit(Owned(a_entry.options.unit)),
				m_limits(a_entry.options),
				m_native(ui::detail::NativeVector(nullptr, a_entry.access.Default(a_defaults), a_entry.options))
			{
				m_native.id = this->id.c_str();
				m_native.format = OrNull(m_format);
				m_native.unit = OrNull(m_unit);
				this->template Accept<V>(a_entry.options);
			}

			const void* Descriptor() const noexcept override { return &m_native; }

			DMUI_Result Send(T& a_object, const PlaceOptions& a_options,
				DMUI_FieldOptions& a_native, DMUI_FieldResult& a_result) const override
			{
				if (!Unstyled(a_options))
					return DMUI_RESULT_INVALID_ARGUMENT;
				// An array of N scalars is laid out as the host's N scalars.
				return this->SendValue(a_object, a_native, a_result);
			}

			void Read(T& a_object, std::string_view a_text) const override
			{
				std::array<V, N> parsed{};
				if (!FromText(a_text, parsed))
					return;
				for (auto& component : parsed)
					component = m_limits.Apply(component);
				this->access.Set(a_object, parsed);
			}

		private:
			std::string m_format;
			std::string m_unit;
			Limits<V> m_limits;
			DMUI_VectorDescriptor m_native;
		};

		template <class T>
		class KeyField final : public ValueField<T, std::string>
		{
		public:
			KeyField(const Key<T>& a_entry, const T& a_defaults) :
				ValueField<T, std::string>(DMUI_FIELD_KIND_KEY_CAPTURE, a_entry.id, a_entry.access, a_entry.options),
				m_default(a_entry.access.Default(a_defaults))
			{
				m_native.id = this->id.c_str();
				m_native.binding = m_default.c_str();
				m_native.slot = a_entry.options.gamepad ? DMUI_KEY_CAPTURE_SLOT_GAMEPAD : DMUI_KEY_CAPTURE_SLOT_KEYBOARD_MOUSE;
				m_native.flags = a_entry.options.allowClear ? DMUI_KEY_CAPTURE_ALLOW_CLEAR : 0u;
			}

			const void* Descriptor() const noexcept override { return &m_native; }

			DMUI_Result Send(T& a_object, const PlaceOptions& a_options,
				DMUI_FieldOptions& a_native, DMUI_FieldResult& a_result) const override
			{
				if (!Unstyled(a_options))
					return DMUI_RESULT_INVALID_ARGUMENT;
				char buffer[DMUI_KEY_CHORD_CAPACITY]{};
				this->access.Get(a_object).copy(buffer, sizeof(buffer) - 1);
				const auto result = ui::checked::Field(this->id.c_str(), buffer, sizeof(buffer), &a_native, &a_result);
				if (a_result.changed != 0)
					this->access.Set(a_object, std::string{ buffer, strnlen(buffer, sizeof(buffer)) });
				return result;
			}

		private:
			std::string m_default;
			DMUI_KeyCaptureDescriptor m_native{ Sized<DMUI_KeyCaptureDescriptor>() };
		};

		// Text as one line that survives Restore's trimming: backslash
		// escapes for line breaks, tabs, and a space at either end.
		inline void EscapeText(std::string_view a_text, std::string& a_out)
		{
			for (size_t i = 0; i < a_text.size(); ++i)
			{
				const auto edge = i == 0 || i + 1 == a_text.size();
				switch (a_text[i])
				{
				case '\\':
					a_out += "\\\\";
					break;
				case '\n':
					a_out += "\\n";
					break;
				case '\r':
					a_out += "\\r";
					break;
				case '\t':
					a_out += "\\t";
					break;
				case ' ':
					a_out += edge ? "\\s" : " ";
					break;
				default:
					a_out += a_text[i];
				}
			}
		}

		[[nodiscard]] inline std::string UnescapeText(std::string_view a_text)
		{
			std::string text;
			for (size_t i = 0; i < a_text.size(); ++i)
			{
				if (a_text[i] != '\\' || i + 1 == a_text.size())
				{
					text += a_text[i];
					continue;
				}
				switch (a_text[++i])
				{
				case 'n':
					text += '\n';
					break;
				case 'r':
					text += '\r';
					break;
				case 't':
					text += '\t';
					break;
				case 's':
					text += ' ';
					break;
				default:
					text += a_text[i];
				}
			}
			return text;
		}

		template <class T>
		class TextField final : public DeclaredField<T>
		{
		public:
			TextField(const Text<T>& a_entry, const T& a_defaults) :
				DeclaredField<T>(DMUI_FIELD_KIND_TEXT, a_entry.id, a_entry.options),
				m_member(a_entry.member),
				m_hint(Owned(a_entry.options.hint)),
				m_default((a_defaults.*a_entry.member).Text())
			{
				m_native.hint = OrNull(m_hint);
				m_native.maxBytes = a_entry.options.maxBytes;
				m_native.lines = a_entry.options.lines;
				this->defaultText = m_default.c_str();
			}

			const void* Descriptor() const noexcept override { return &m_native; }

			DMUI_Result Send(T& a_object, const PlaceOptions& a_options,
				DMUI_FieldOptions& a_native, DMUI_FieldResult& a_result) const override
			{
				if (!Unstyled(a_options))
					return DMUI_RESULT_INVALID_ARGUMENT;
				ui::detail::TextBufferLoan loan{ a_object.*m_member };
				// Text replaced from code is shown by a one-frame override.
				auto reloaded = m_native;
				if (loan.Reloading())
				{
					reloaded.flags |= DMUI_TEXT_INPUT_RELOAD;
					reloaded.cursor = loan.Cursor();
					a_native.descriptor = &reloaded;
				}
				const auto result = ui::checked::Field(this->id.c_str(), loan.Native(), sizeof(DMUI_TextBuffer), &a_native, &a_result);
				if (result == DMUI_RESULT_OK)
					loan.Sent();
				return result;
			}

			void Reset(T& a_object, const T& a_defaults) const override { a_object.*m_member = a_defaults.*m_member; }
			void Write(const T& a_object, std::string& a_out) const override { EscapeText((a_object.*m_member).Text(), a_out); }
			void Read(T& a_object, std::string_view a_text) const override { (a_object.*m_member).Replace(UnescapeText(a_text)); }

		private:
			TextInputValue T::* m_member;
			std::string m_hint;
			std::string m_default;
			DMUI_TextInputOptions m_native{ Sized<DMUI_TextInputOptions>() };
		};
	}

	template <std::default_initializable T>
	class Fields
	{
	public:
		// Sections, notes, and fields in the order the page shows them.
		template <class... Entries>
		explicit Fields(Entries&&... a_entries)
		{
			m_entries.reserve(sizeof...(Entries));
			(Add(a_entries), ...);
		}

		Fields(const Fields&) = delete;
		Fields& operator=(const Fields&) = delete;

		// Appends one entry, for a list built at run time. Finish adding
		// before the list is given to Client::AddPage.
		void Add(const Section& a_section)
		{
			m_section = (m_entries.emplace_back().section = std::make_unique<detail::SectionItem>(a_section)).get();
		}
		void Add(const Note& a_note)
		{
			auto& entry = m_entries.emplace_back();
			entry.note = detail::Owned(a_note.text);
			entry.noteTone = a_note.tone;
		}
		void Add(const Bool<T>& a_entry) { AddValue<detail::ToggleField<T>>(a_entry); }
		template <class V>
		void Add(const Number<T, V>& a_entry) { AddValue<detail::NumberField<T, V>>(a_entry); }
		template <class V>
		void Add(const Choice<T, V>& a_entry) { AddValue<detail::ChoiceField<T, V>>(a_entry); }
		void Add(const Color<T>& a_entry) { AddValue<detail::ColorField<T>>(a_entry); }
		template <class V, size_t N>
		void Add(const Vector<T, V, N>& a_entry) { AddValue<detail::VectorField<T, V, N>>(a_entry); }
		void Add(const Key<T>& a_entry) { AddValue<detail::KeyField<T>>(a_entry); }
		void Add(const Text<T>& a_entry) { AddField(std::make_unique<detail::TextField<T>>(a_entry, m_defaults), a_entry.member); }

		// Draws every row, each section around its fields. The result is true
		// when any value changed, and completed when any edit ended; a row's
		// Reset counts as both.
		ui::Edit PlaceAll(T& a_object) const
		{
			ui::Edit total;
			for (size_t i = 0; i < m_entries.size();)
			{
				const auto* const section = m_entries[i].section.get();
				if (!section)
				{
					PlaceEntry(a_object, m_entries[i++], total);
					continue;
				}
				const ui::Section scope{ section->id, { .title = detail::OrNull(section->title), .icon = detail::OrNull(section->icon),
					.collapsible = section->collapsible, .collapsed = section->collapsed } };
				const bool visible{ scope };
				for (++i; i < m_entries.size() && !m_entries[i].section; ++i)
				{
					if (visible)
						PlaceEntry(a_object, m_entries[i], total);
				}
			}
			return total;
		}

		// Draws the row of one member, wherever the page wants it. A member
		// that is not in the list fails the page.
		template <class V>
		ui::Edit Place(T& a_object, V T::* a_member, const PlaceOptions& a_options = {}) const
		{
			const auto offset = Offset(a_member);
			for (const auto& entry : m_entries)
			{
				if (entry.field && entry.field->offset == offset)
					return PlaceField(a_object, *entry.field, a_options);
			}
			ui::detail::Record(DMUI_RESULT_FIELD_NOT_FOUND, "Fields::Place");
			return {};
		}

		// The same, by id: the way to place a bound field.
		ui::Edit Place(T& a_object, std::string_view a_id, const PlaceOptions& a_options = {}) const
		{
			if (const auto* const field = Find(a_id))
				return PlaceField(a_object, *field, a_options);
			ui::detail::Record(DMUI_RESULT_FIELD_NOT_FOUND, "Fields::Place");
			return {};
		}

		// Writes every field's default: for a member that of a fresh T, or of
		// a_defaults; for a bound field the default given to Bind.
		void Reset(T& a_object) const { Reset(a_object, m_defaults); }
		void Reset(T& a_object, const T& a_defaults) const
		{
			for (const auto& entry : m_entries)
			{
				if (entry.field)
					entry.field->Reset(a_object, a_defaults);
			}
		}

		// Every field's value as text, one "id = value" line each under its
		// "[section]", for a file or to undo a session's edits.
		[[nodiscard]] std::string Snapshot(const T& a_object) const
		{
			std::string text;
			for (const auto& entry : m_entries)
			{
				if (entry.section)
				{
					if (!text.empty())
						text += '\n';
					text.append("[").append(entry.section->id).append("]\n");
				}
				else if (entry.field)
				{
					text.append(entry.field->id).append(" = ");
					entry.field->Write(a_object, text);
					text += '\n';
				}
			}
			return text;
		}

		// Reads Snapshot's text back. A field is found by id, whatever section
		// it is under. A line that names no field or holds no valid value is
		// skipped, and a number is held to its accepted limits.
		void Restore(T& a_object, std::string_view a_text) const
		{
			while (!a_text.empty())
			{
				const auto lineEnd = a_text.find('\n');
				const auto line = detail::Trimmed(a_text.substr(0, lineEnd));
				a_text.remove_prefix(lineEnd == std::string_view::npos ? a_text.size() : lineEnd + 1);
				const auto equals = line.find('=');
				if (line.empty() || line.front() == '[' || line.front() == ';' || equals == std::string_view::npos)
					continue;
				if (const auto* const field = Find(detail::Trimmed(line.substr(0, equals))))
					field->Read(a_object, detail::Trimmed(line.substr(equals + 1)));
			}
		}

		// For Client::AddPage: appends one declaration per field. They point
		// into this object and at a_pageId, which must both stay alive.
		void Declare(const char* a_pageId, std::vector<DMUI_FieldDeclaration>& a_declarations) const
		{
			for (const auto& entry : m_entries)
			{
				if (!entry.field)
					continue;
				const auto& field = *entry.field;
				auto declaration = detail::Sized<DMUI_FieldDeclaration>();
				declaration.kind = field.kind;
				declaration.id = field.id.c_str();
				declaration.label = field.label.c_str();
				declaration.help = detail::OrNull(field.help);
				declaration.pageId = a_pageId;
				declaration.sections = field.section;
				declaration.sectionCount = field.section ? 1u : 0u;
				declaration.searchWords = detail::OrNull(field.searchWords);
				declaration.descriptor = field.Descriptor();
				declaration.defaultText = field.defaultText;
				declaration.flags = field.acceptedFlags |
					(field.restartRequired ? DMUI_FIELD_DECLARATION_RESTART_REQUIRED : 0u);
				declaration.acceptedMinimum = field.acceptedMinimum;
				declaration.acceptedMaximum = field.acceptedMaximum;
				a_declarations.push_back(declaration);
			}
		}

	private:
		struct Entry
		{
			std::unique_ptr<detail::DeclaredField<T>> field;
			std::unique_ptr<detail::SectionItem> section;
			std::string note;
			ui::Tone noteTone{};
		};

		template <class Field, class Source>
		void AddValue(const Source& a_entry)
		{
			AddField(std::make_unique<Field>(a_entry, m_defaults), a_entry.access.Member());
		}

		// a_member is null for a bound field.
		template <class V>
		void AddField(std::unique_ptr<detail::DeclaredField<T>> a_field, V T::* a_member)
		{
			if (a_member)
				a_field->offset = Offset(a_member);
			a_field->section = m_section ? &m_section->native : nullptr;
			m_entries.emplace_back().field = std::move(a_field);
		}

		[[nodiscard]] const detail::DeclaredField<T>* Find(std::string_view a_id) const noexcept
		{
			for (const auto& entry : m_entries)
			{
				if (entry.field && entry.field->id == a_id)
					return entry.field.get();
			}
			return nullptr;
		}

		template <class V>
		[[nodiscard]] size_t Offset(V T::* a_member) const noexcept
		{
			return static_cast<size_t>(
				reinterpret_cast<const char*>(std::addressof(m_defaults.*a_member)) -
				reinterpret_cast<const char*>(std::addressof(m_defaults)));
		}

		void PlaceEntry(T& a_object, const Entry& a_entry, ui::Edit& a_total) const
		{
			if (!a_entry.field)
			{
				ui::Text(a_entry.note, { .tone = a_entry.noteTone, .wrap = true });
				return;
			}
			const auto edit = PlaceField(a_object, *a_entry.field, {});
			a_total.changed |= edit.changed;
			a_total.completed |= edit.completed;
		}

		static ui::Edit PlaceField(T& a_object, const detail::DeclaredField<T>& a_field, const PlaceOptions& a_options)
		{
			if (a_field.visibleIf && !a_field.visibleIf(a_object))
				return {};
			std::optional<ui::Disabled> disabled;
			if (a_field.enabledIf && !a_field.enabledIf(a_object))
				disabled.emplace();

			auto native = detail::Sized<DMUI_FieldOptions>();
			native.label = a_options.label.c_str();
			native.flags =
				(a_options.noLabel ? DMUI_FIELD_OPTION_NO_LABEL : 0u) |
				(a_options.unavailable ? DMUI_FIELD_OPTION_VALUE_UNAVAILABLE : 0u);
			auto feedback = detail::Sized<DMUI_FieldFeedback>();
			if (!a_options.feedback.message.empty())
			{
				feedback.severity = static_cast<DMUI_Severity>(a_options.feedback.severity);
				feedback.message = a_options.feedback.message.c_str();
				native.feedback = &feedback;
			}
			auto result = detail::Sized<DMUI_FieldResult>();
			ui::detail::Record(a_field.Send(a_object, a_options, native, result), "field", a_field.id.c_str());
			return { result.changed != 0, result.completed != 0 };
		}

		// Declared before the entries: they read their defaults from it.
		T m_defaults{};
		std::vector<Entry> m_entries;
		detail::SectionItem* m_section{};
	};
}
