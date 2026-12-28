#pragma once

#include <DearModdingUI/TextInput.h>
#include <DearModdingUI/UI.h>

#include <algorithm>
#include <deque>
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
//           { .label = "Fog distance", .enabledIf = &Weather::fog },
//           { .min = 0, .max = 100 } },
//   };
//
//   kWeatherFields.PlaceAll(g_weather);
//
// - The list describes the type; a page passes the object it edits.
// - An entry takes the field's id, the member it edits, what the row says,
//   then the options of the ui:: control it draws.
// - Field ids are unique within the mod.
// - Give the list to Client::AddPage so search finds its fields before the page
//   was ever opened, and keep it alive as long as the client.

namespace dmui
{
	// A bool member of T, or a function of const T&.
	template <class T>
	class Condition
	{
	public:
		Condition() noexcept = default;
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

	// What a field's row says, whatever control it draws.
	template <class T>
	struct FieldInfo
	{
		// Required: it titles the row and its search result.
		CStr label;
		// The row's tooltip.
		CStr help;
		// Shows the restart badge beside the label.
		bool restartRequired{};
		// For a value with no known default: no changed mark and no Reset.
		bool noDefault{};
		// The row is greyed out while this is false.
		Condition<T> enabledIf;
		// The row is left out while this is false. It stays in search.
		Condition<T> visibleIf;
		// Matched by search and never shown.
		CStr searchWords;
	};

	// A value reached through functions instead of a member.
	template <class T, class V>
	struct Binding
	{
		std::function<V(const T&)> get;
		std::function<void(T&, const V&)> set;
		V defaultValue{};
	};

	// Takes a member's place for a value outside T; such a field is placed by
	// id. Name T; V is the type of a_default, which Reset writes:
	//   dmui::Bind<Game>(GetTimescale, SetTimescale, 20.0f)
	template <class T, class V>
	[[nodiscard]] Binding<T, V> Bind(
		std::type_identity_t<std::function<V(const T&)>> a_get,
		std::type_identity_t<std::function<void(T&, const V&)>> a_set,
		V a_default)
	{
		return { std::move(a_get), std::move(a_set), std::move(a_default) };
	}

	// What a Choice picks from: a list, or a function called each frame whose
	// result stays valid until the row is drawn.
	template <class T, class V>
	class Choices
	{
	public:
		Choices(std::initializer_list<ui::ChoiceOption<V>> a_list DMUI_LIFETIMEBOUND) noexcept :
			m_list(a_list) {}
		template <class Range>
			requires std::convertible_to<const Range&, std::span<const ui::ChoiceOption<V>>>
		Choices(const Range& a_range DMUI_LIFETIMEBOUND) noexcept :
			m_list(a_range) {}
		template <class Source>
			requires std::is_invocable_r_v<View<ui::ChoiceOption<V>>, const Source&, const T&>
		Choices(Source a_source) :
			m_source(std::move(a_source)) {}

		[[nodiscard]] View<ui::ChoiceOption<V>> List() const noexcept { return m_list; }
		[[nodiscard]] const std::function<View<ui::ChoiceOption<V>>(const T&)>& Source() const noexcept { return m_source; }

	private:
		View<ui::ChoiceOption<V>> m_list;
		std::function<View<ui::ChoiceOption<V>>(const T&)> m_source;
	};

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

		// Each kind adds the constructors that deduce T and V, and its options.
		template <class T, class V>
		struct Entry
		{
			CStr id;
			Access<T, V> access;
			FieldInfo<T> info;
		};
	}

	// ---- The entries of a list ----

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

	// A checkbox.
	template <class T>
	struct Bool : detail::Entry<T, bool>
	{
		Bool(CStr a_id, bool T::* a_member, FieldInfo<T> a_info) :
			detail::Entry<T, bool>{ a_id, a_member, std::move(a_info) } {}
		Bool(CStr a_id, Binding<T, bool> a_binding, FieldInfo<T> a_info) :
			detail::Entry<T, bool>{ a_id, std::move(a_binding), std::move(a_info) } {}
	};

	// A slider, drag, or typed input for one number.
	template <class T, detail::Scalar V>
	struct Number : detail::Entry<T, V>
	{
		Number(CStr a_id, V T::* a_member, FieldInfo<T> a_info, ui::NumericOptions<V> a_options = {}) :
			detail::Entry<T, V>{ a_id, a_member, std::move(a_info) }, options(a_options) {}
		Number(CStr a_id, Binding<T, V> a_binding, FieldInfo<T> a_info, ui::NumericOptions<V> a_options = {}) :
			detail::Entry<T, V>{ a_id, std::move(a_binding), std::move(a_info) }, options(a_options) {}

		ui::NumericOptions<V> options;
	};

	// One of several options; the value is the picked option's.
	template <class T, std::equality_comparable V>
	struct Choice : detail::Entry<T, V>
	{
		Choice(CStr a_id, V T::* a_member, FieldInfo<T> a_info, std::type_identity_t<Choices<T, V>> a_choices, ui::ChoiceOptions a_options = {}) :
			detail::Entry<T, V>{ a_id, a_member, std::move(a_info) }, choices(std::move(a_choices)), options(a_options) {}
		Choice(CStr a_id, Binding<T, V> a_binding, FieldInfo<T> a_info, std::type_identity_t<Choices<T, V>> a_choices, ui::ChoiceOptions a_options = {}) :
			detail::Entry<T, V>{ a_id, std::move(a_binding), std::move(a_info) }, choices(std::move(a_choices)), options(a_options) {}

		Choices<T, V> choices;
		ui::ChoiceOptions options;
	};

	// A color packed 0xRRGGBBAA.
	template <class T>
	struct Color : detail::Entry<T, uint32_t>
	{
		Color(CStr a_id, uint32_t T::* a_member, FieldInfo<T> a_info, ui::ColorEditOptions a_options = {}) :
			detail::Entry<T, uint32_t>{ a_id, a_member, std::move(a_info) }, options(a_options) {}
		Color(CStr a_id, Binding<T, uint32_t> a_binding, FieldInfo<T> a_info, ui::ColorEditOptions a_options = {}) :
			detail::Entry<T, uint32_t>{ a_id, std::move(a_binding), std::move(a_info) }, options(a_options) {}

		ui::ColorEditOptions options;
	};

	// Two to four numbers of one type.
	template <class T, detail::Scalar V, size_t N>
		requires(N >= 2 && N <= 4)
	struct Vector : detail::Entry<T, std::array<V, N>>
	{
		Vector(CStr a_id, std::array<V, N> T::* a_member, FieldInfo<T> a_info, ui::VectorOptions<V> a_options = {}) :
			detail::Entry<T, std::array<V, N>>{ a_id, a_member, std::move(a_info) }, options(a_options) {}
		Vector(CStr a_id, Binding<T, std::array<V, N>> a_binding, FieldInfo<T> a_info, ui::VectorOptions<V> a_options = {}) :
			detail::Entry<T, std::array<V, N>>{ a_id, std::move(a_binding), std::move(a_info) }, options(a_options) {}

		ui::VectorOptions<V> options;
	};

	// Chord text such as "Ctrl+F5"; empty or "none" is unbound.
	template <class T>
	struct Key : detail::Entry<T, std::string>
	{
		Key(CStr a_id, std::string T::* a_member, FieldInfo<T> a_info, ui::KeyCaptureOptions a_options = {}) :
			detail::Entry<T, std::string>{ a_id, a_member, std::move(a_info) }, options(a_options) {}
		Key(CStr a_id, Binding<T, std::string> a_binding, FieldInfo<T> a_info, ui::KeyCaptureOptions a_options = {}) :
			detail::Entry<T, std::string>{ a_id, std::move(a_binding), std::move(a_info) }, options(a_options) {}

		ui::KeyCaptureOptions options;
	};

	// A member is a TextInputValue. A binding is over a std::string and the
	// list keeps its one editing buffer, so place it for one object.
	template <class T>
	struct Text
	{
		Text(CStr a_id, TextInputValue T::* a_member, FieldInfo<T> a_info, ui::TextInputOptions a_options = {}) :
			id(a_id), member(a_member), info(std::move(a_info)), options(std::move(a_options)) {}
		Text(CStr a_id, Binding<T, std::string> a_binding, FieldInfo<T> a_info, ui::TextInputOptions a_options = {}) :
			id(a_id), binding(std::move(a_binding)), info(std::move(a_info)), options(std::move(a_options)) {}

		CStr id;
		TextInputValue T::* member{};
		Binding<T, std::string> binding;
		FieldInfo<T> info;
		ui::TextInputOptions options;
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
		struct FieldsAccess;

		struct SectionItem
		{
			explicit SectionItem(const Section& a_section) :
				id(a_section.id.empty() ? "" : a_section.id.c_str()),
				title(a_section.title.empty() ? "" : a_section.title.c_str()),
				icon(a_section.icon.empty() ? "" : a_section.icon.c_str()),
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

		// One declared field of T; owns everything its descriptor points at.
		template <class T>
		class DeclaredField
		{
			// First, so Keep works while the members below are initialized.
			std::deque<std::string> m_strings;

		public:
			virtual ~DeclaredField() = default;
			DeclaredField(const DeclaredField&) = delete;
			DeclaredField& operator=(const DeclaredField&) = delete;

			// Sets the kind's descriptor, which holds the default value.
			virtual void Describe(DMUI_FieldDeclaration& a_declaration) const noexcept = 0;
			[[nodiscard]] virtual bool Accepts(const PlaceOptions& a_options) const noexcept
			{
				return std::holds_alternative<std::monostate>(a_options.style);
			}
			// Calls field() for a_object's value and writes an edit back. May
			// point a_native.descriptor at one built for this frame.
			[[nodiscard]] virtual DMUI_Result Send(T& a_object, const PlaceOptions& a_options,
				DMUI_FieldOptions& a_native, DMUI_FieldResult& a_result) const = 0;
			virtual void Reset(T& a_object, const T& a_defaults) const = 0;

			DMUI_FieldKind kind;
			const char* id;
			const char* label;
			const char* help;
			const char* searchWords;
			bool restartRequired;
			bool noDefault;
			Condition<T> enabledIf;
			Condition<T> visibleIf;
			// Where the member sits in T, which is how Place finds it by
			// member. SIZE_MAX for a bound field.
			size_t offset{ SIZE_MAX };
			const DMUI_FieldSection* section{};

		protected:
			DeclaredField(DMUI_FieldKind a_kind, CStr a_id, const FieldInfo<T>& a_info) :
				kind(a_kind),
				id(Keep(a_id.empty() ? CStr{ "" } : a_id)),
				label(Keep(a_info.label)),
				help(Keep(a_info.help)),
				searchWords(Keep(a_info.searchWords)),
				restartRequired(a_info.restartRequired),
				noDefault(a_info.noDefault),
				enabledIf(a_info.enabledIf),
				visibleIf(a_info.visibleIf)
			{}

			// A copy that stays put as long as the field; null for none.
			[[nodiscard]] const char* Keep(CStr a_text)
			{
				return a_text.c_str() ? m_strings.emplace_back(a_text.c_str()).c_str() : nullptr;
			}
		};

		// A field with a value of type V, read and written through its Access.
		template <class T, class V>
		class ValueField : public DeclaredField<T>
		{
		public:
			void Reset(T& a_object, const T& a_defaults) const override { access.Set(a_object, access.Default(a_defaults)); }

			Access<T, V> access;

		protected:
			ValueField(DMUI_FieldKind a_kind, const Entry<T, V>& a_entry) :
				DeclaredField<T>(a_kind, a_entry.id, a_entry.info), access(a_entry.access)
			{}

			// Sends a value the host edits as V itself.
			[[nodiscard]] DMUI_Result SendValue(T& a_object, DMUI_FieldOptions& a_native, DMUI_FieldResult& a_result) const
			{
				auto value = access.Get(a_object);
				const auto result = ui::checked::Field(this->id, &value, sizeof(V), &a_native, &a_result);
				if (a_result.changed != 0)
					access.Set(a_object, value);
				return result;
			}
		};

		template <class T>
		class ToggleField final : public ValueField<T, bool>
		{
		public:
			ToggleField(const Bool<T>& a_entry, const T& a_defaults) :
				ValueField<T, bool>(DMUI_FIELD_KIND_TOGGLE, a_entry)
			{
				m_native.id = this->id;
				m_native.value = a_entry.access.Default(a_defaults) ? 1u : 0u;
			}

			void Describe(DMUI_FieldDeclaration& a_declaration) const noexcept override { a_declaration.descriptor = &m_native; }

			DMUI_Result Send(T& a_object, const PlaceOptions&, DMUI_FieldOptions& a_native, DMUI_FieldResult& a_result) const override
			{
				uint32_t value = this->access.Get(a_object) ? 1u : 0u;
				const auto result = ui::checked::Field(this->id, &value, sizeof(value), &a_native, &a_result);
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
				ValueField<T, V>(DMUI_FIELD_KIND_NUMERIC, a_entry),
				m_native(ui::detail::NativeNumeric(this->id, a_entry.access.Default(a_defaults), a_entry.options))
			{
				m_native.format = this->Keep(a_entry.options.format);
				m_native.unit = this->Keep(a_entry.options.unit);
			}

			void Describe(DMUI_FieldDeclaration& a_declaration) const noexcept override { a_declaration.descriptor = &m_native; }

			bool Accepts(const PlaceOptions& a_options) const noexcept override
			{
				return !std::holds_alternative<ui::ChoiceStyle>(a_options.style);
			}

			DMUI_Result Send(T& a_object, const PlaceOptions& a_options, DMUI_FieldOptions& a_native, DMUI_FieldResult& a_result) const override
			{
				auto styled = m_native;
				if (const auto* const style = std::get_if<ui::NumericStyle>(&a_options.style))
				{
					constexpr auto bounds = DMUI_NUMERIC_HAS_MINIMUM | DMUI_NUMERIC_HAS_MAXIMUM;
					styled.presentation = ui::detail::Presentation(*style, (m_native.flags & bounds) == bounds);
					a_native.descriptor = &styled;
				}
				return this->SendValue(a_object, a_native, a_result);
			}

		private:
			DMUI_NumericDescriptor m_native;
		};

		template <class T, class V>
		class ChoiceField final : public ValueField<T, V>
		{
		public:
			ChoiceField(const Choice<T, V>& a_entry, const T& a_defaults) :
				ValueField<T, V>(DMUI_FIELD_KIND_CHOICE, a_entry),
				m_source(a_entry.choices.Source()),
				m_default(a_entry.access.Default(a_defaults))
			{
				// A list from a function declares no options.
				for (const auto& option : a_entry.choices.List())
				{
					auto& kept = m_options.emplace_back(option);
					kept.label = this->Keep(option.label);
					kept.tooltip = this->Keep(option.tooltip);
					m_natives.push_back(ui::detail::Native(kept));
				}
				m_native.id = this->id;
				m_native.options = m_natives.data();
				m_native.optionCount = static_cast<uint32_t>(m_natives.size());
				m_native.unmatchedLabel = this->Keep(a_entry.options.unmatchedLabel);
				m_native.selected = IndexOf(m_options, m_default);
				m_native.presentation = static_cast<DMUI_ChoicePresentation>(a_entry.options.style);
			}

			void Describe(DMUI_FieldDeclaration& a_declaration) const noexcept override { a_declaration.descriptor = &m_native; }

			bool Accepts(const PlaceOptions& a_options) const noexcept override
			{
				return !std::holds_alternative<ui::NumericStyle>(a_options.style);
			}

			DMUI_Result Send(T& a_object, const PlaceOptions& a_options, DMUI_FieldOptions& a_native, DMUI_FieldResult& a_result) const override
			{
				const View<ui::ChoiceOption<V>> options = m_source ? m_source(a_object) : View<ui::ChoiceOption<V>>(m_options);
				auto frame = m_native;
				SmallArray<DMUI_ChoiceOption, 16> natives{ m_source ? options.size() : 0 };
				if (m_source)
				{
					for (size_t i = 0; i < options.size(); ++i)
						natives[i] = ui::detail::Native(options.data()[i]);
					frame.options = natives.data();
					frame.optionCount = static_cast<uint32_t>(natives.size());
					frame.selected = IndexOf(options, m_default);
					a_native.descriptor = &frame;
				}
				if (const auto* const style = std::get_if<ui::ChoiceStyle>(&a_options.style))
				{
					frame.presentation = static_cast<DMUI_ChoicePresentation>(*style);
					a_native.descriptor = &frame;
				}

				// The host sees the option's index; the value stays V.
				auto selected = IndexOf(options, this->access.Get(a_object));
				const auto result = ui::checked::Field(this->id, &selected, sizeof(selected), &a_native, &a_result);
				if (a_result.changed == 0)
					return result;
				if (selected >= 0 && static_cast<size_t>(selected) < options.size())
					this->access.Set(a_object, options.data()[selected].value);
				else
					a_result.changed = a_result.completed = a_result.reset = 0;
				return result;
			}

		private:
			template <class Options>
			[[nodiscard]] static int32_t IndexOf(const Options& a_options, const V& a_value)
			{
				int32_t index{};
				for (const auto& option : a_options)
				{
					if (option.value == a_value)
						return index;
					++index;
				}
				return -1;
			}

			std::function<View<ui::ChoiceOption<V>>(const T&)> m_source;
			V m_default;
			std::vector<ui::ChoiceOption<V>> m_options;
			std::vector<DMUI_ChoiceOption> m_natives;
			DMUI_ChoiceDescriptor m_native{ Sized<DMUI_ChoiceDescriptor>() };
		};

		template <class T>
		class ColorField final : public ValueField<T, uint32_t>
		{
		public:
			ColorField(const Color<T>& a_entry, const T& a_defaults) :
				ValueField<T, uint32_t>(DMUI_FIELD_KIND_COLOR, a_entry)
			{
				for (const auto& preset : a_entry.options.presets)
				{
					auto native = ui::detail::Native(preset);
					native.name = this->Keep(preset.name);
					native.tooltip = this->Keep(preset.tooltip);
					m_presets.push_back(native);
				}
				m_native.id = this->id;
				m_native.presets = m_presets.data();
				m_native.presetCount = static_cast<uint32_t>(m_presets.size());
				m_native.presetsLabel = this->Keep(a_entry.options.presetsLabel);
				m_native.rgba = a_entry.access.Default(a_defaults);
				m_native.flags = a_entry.options.alpha ? DMUI_COLOR_EDIT_ALPHA : 0u;
			}

			void Describe(DMUI_FieldDeclaration& a_declaration) const noexcept override { a_declaration.descriptor = &m_native; }

			DMUI_Result Send(T& a_object, const PlaceOptions&, DMUI_FieldOptions& a_native, DMUI_FieldResult& a_result) const override
			{
				return this->SendValue(a_object, a_native, a_result);
			}

		private:
			std::vector<DMUI_ColorPreset> m_presets;
			DMUI_ColorEditDescriptor m_native{ Sized<DMUI_ColorEditDescriptor>() };
		};

		template <class T, Scalar V, size_t N>
		class VectorField final : public ValueField<T, std::array<V, N>>
		{
		public:
			VectorField(const Vector<T, V, N>& a_entry, const T& a_defaults) :
				ValueField<T, std::array<V, N>>(DMUI_FIELD_KIND_VECTOR, a_entry),
				m_native(ui::detail::NativeVector(this->id, a_entry.access.Default(a_defaults), a_entry.options))
			{
				m_native.format = this->Keep(a_entry.options.format);
				m_native.unit = this->Keep(a_entry.options.unit);
			}

			void Describe(DMUI_FieldDeclaration& a_declaration) const noexcept override { a_declaration.descriptor = &m_native; }

			// An array of N scalars is laid out as the host's N scalars.
			DMUI_Result Send(T& a_object, const PlaceOptions&, DMUI_FieldOptions& a_native, DMUI_FieldResult& a_result) const override
			{
				return this->SendValue(a_object, a_native, a_result);
			}

		private:
			DMUI_VectorDescriptor m_native;
		};

		template <class T>
		class KeyField final : public ValueField<T, std::string>
		{
		public:
			KeyField(const Key<T>& a_entry, const T& a_defaults) :
				ValueField<T, std::string>(DMUI_FIELD_KIND_KEY_CAPTURE, a_entry),
				m_native(ui::detail::NativeKeyCapture(this->id, this->Keep(a_entry.access.Default(a_defaults)), a_entry.options))
			{
				m_native.displayText = this->Keep(a_entry.options.displayText);
				m_native.tooltip = this->Keep(a_entry.options.tooltip);
				m_native.warning = this->Keep(a_entry.options.warning);
			}

			void Describe(DMUI_FieldDeclaration& a_declaration) const noexcept override { a_declaration.descriptor = &m_native; }

			DMUI_Result Send(T& a_object, const PlaceOptions&, DMUI_FieldOptions& a_native, DMUI_FieldResult& a_result) const override
			{
				char buffer[DMUI_KEY_CHORD_CAPACITY]{};
				this->access.Get(a_object).copy(buffer, sizeof(buffer) - 1);
				const auto result = ui::checked::Field(this->id, buffer, sizeof(buffer), &a_native, &a_result);
				if (a_result.changed != 0)
					this->access.Set(a_object, std::string{ buffer, strnlen(buffer, sizeof(buffer)) });
				return result;
			}

		private:
			DMUI_KeyCaptureDescriptor m_native;
		};

		template <class T>
		class TextField final : public DeclaredField<T>
		{
		public:
			TextField(const Text<T>& a_entry, const T& a_defaults) :
				DeclaredField<T>(DMUI_FIELD_KIND_TEXT, a_entry.id, a_entry.info),
				m_member(a_entry.member),
				m_binding(a_entry.binding),
				m_styler(a_entry.options.styler),
				m_default(this->Keep(m_member ? CStr{ (a_defaults.*m_member).Text() } : CStr{ m_binding.defaultValue })),
				m_native(ui::detail::NativeTextInput(a_entry.options))
			{
				m_native.hint = this->Keep(a_entry.options.hint);
				m_native.styleUserData = m_styler ? &m_styler : nullptr;
			}

			void Describe(DMUI_FieldDeclaration& a_declaration) const noexcept override
			{
				a_declaration.descriptor = &m_native;
				a_declaration.defaultText = m_default ? m_default : "";
			}

			DMUI_Result Send(T& a_object, const PlaceOptions&, DMUI_FieldOptions& a_native, DMUI_FieldResult& a_result) const override
			{
				// The buffer follows a bound string that something else changed.
				if (!m_member)
				{
					if (auto current = m_binding.get(a_object); current != m_buffer.Text())
						m_buffer.Replace(current);
				}
				auto& value = m_member ? a_object.*m_member : m_buffer;

				DMUI_Result result{};
				{
					ui::detail::TextBufferLoan loan{ value };
					auto frame = m_native;
					loan.Prepare(frame);
					// The declaration keeps no styler, so each placement brings it.
					if (loan.Reloading() || m_styler)
						a_native.descriptor = &frame;
					result = ui::checked::Field(this->id, loan.Native(), sizeof(DMUI_TextBuffer), &a_native, &a_result);
					loan.Finish(result);
				}
				if (!m_member && a_result.changed != 0)
					m_binding.set(a_object, value.Text());
				return result;
			}

			void Reset(T& a_object, const T& a_defaults) const override
			{
				if (m_member)
					a_object.*m_member = a_defaults.*m_member;
				else
					m_binding.set(a_object, m_binding.defaultValue);
			}

		private:
			TextInputValue T::* m_member;
			Binding<T, std::string> m_binding;
			ui::TextStyler m_styler;
			const char* m_default;
			DMUI_TextInputOptions m_native;
			mutable TextInputValue m_buffer;
		};
	}

	template <std::default_initializable T>
	class Fields
	{
	public:
		// Sections, notes, and fields in the order the page shows them.
		template <class... Entries>
		explicit Fields(const Entries&... a_entries)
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
			entry.note = a_note.text.empty() ? "" : a_note.text.c_str();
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
				const ui::Section scope{ section->id, { .title = OrNull(section->title), .icon = OrNull(section->icon),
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

		// Draws one field's row, wherever the page wants it. A member or id
		// that is not in the list fails the page.
		template <class V>
		ui::Edit Place(T& a_object, V T::* a_member, const PlaceOptions& a_options = {}) const
		{
			const auto offset = Offset(a_member);
			return PlaceField(a_object, Find([&](const auto& a_field) { return a_field.offset == offset; }), a_options);
		}
		ui::Edit Place(T& a_object, std::string_view a_id, const PlaceOptions& a_options = {}) const
		{
			return PlaceField(a_object, Find([&](const auto& a_field) { return a_id == a_field.id; }), a_options);
		}

		// Writes every field's default: for a member that of a fresh T, or of
		// a_defaults; for a bound field the default given to Bind. A field
		// with noDefault keeps its value.
		void Reset(T& a_object) const { Reset(a_object, m_defaults); }
		void Reset(T& a_object, const T& a_defaults) const
		{
			for (const auto& entry : m_entries)
			{
				if (entry.field && !entry.field->noDefault)
					entry.field->Reset(a_object, a_defaults);
			}
		}

	private:
		friend struct detail::FieldsAccess;

		struct Entry
		{
			std::unique_ptr<detail::DeclaredField<T>> field;
			std::unique_ptr<detail::SectionItem> section;
			std::string note;
			ui::Tone noteTone{};
		};

		// The declarations point into this object and at a_pageId.
		void Declare(const char* a_pageId, std::vector<DMUI_FieldDeclaration>& a_declarations) const
		{
			for (const auto& entry : m_entries)
			{
				if (!entry.field)
					continue;
				const auto& field = *entry.field;
				auto declaration = detail::Sized<DMUI_FieldDeclaration>();
				declaration.kind = field.kind;
				declaration.id = field.id;
				declaration.label = field.label;
				declaration.help = field.help;
				declaration.pageId = a_pageId;
				declaration.sections = field.section;
				declaration.sectionCount = field.section ? 1u : 0u;
				declaration.searchWords = field.searchWords;
				declaration.flags =
					(field.restartRequired ? DMUI_FIELD_DECLARATION_RESTART_REQUIRED : 0u) |
					(field.noDefault ? DMUI_FIELD_DECLARATION_NO_DEFAULT : 0u);
				field.Describe(declaration);
				a_declarations.push_back(declaration);
			}
		}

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

		// Null for none, which is how the host tells "not given" apart.
		[[nodiscard]] static const char* OrNull(const std::string& a_text) noexcept
		{
			return a_text.empty() ? nullptr : a_text.c_str();
		}

		template <class V>
		[[nodiscard]] size_t Offset(V T::* a_member) const noexcept
		{
			return static_cast<size_t>(
				reinterpret_cast<const char*>(std::addressof(m_defaults.*a_member)) -
				reinterpret_cast<const char*>(std::addressof(m_defaults)));
		}

		template <class Match>
		[[nodiscard]] const detail::DeclaredField<T>* Find(Match&& a_match) const
		{
			for (const auto& entry : m_entries)
			{
				if (entry.field && a_match(*entry.field))
					return entry.field.get();
			}
			return nullptr;
		}

		void PlaceEntry(T& a_object, const Entry& a_entry, ui::Edit& a_total) const
		{
			if (!a_entry.field)
			{
				ui::Text(a_entry.note, { .tone = a_entry.noteTone, .wrap = true });
				return;
			}
			const auto edit = PlaceField(a_object, a_entry.field.get(), {});
			a_total.changed |= edit.changed;
			a_total.completed |= edit.completed;
		}

		static ui::Edit PlaceField(T& a_object, const detail::DeclaredField<T>* a_field, const PlaceOptions& a_options)
		{
			if (!a_field)
			{
				ui::detail::Record(DMUI_RESULT_FIELD_NOT_FOUND, "Fields::Place");
				return {};
			}
			if (!a_field->Accepts(a_options))
			{
				ui::detail::Record(DMUI_RESULT_INVALID_ARGUMENT, "Fields::Place", a_field->id);
				return {};
			}
			if (a_field->visibleIf && !a_field->visibleIf(a_object))
				return {};
			std::optional<ui::Disabled> disabled;
			if (a_field->enabledIf && !a_field->enabledIf(a_object))
				disabled.emplace();

			auto native = detail::Sized<DMUI_FieldOptions>();
			// Only null keeps the declared label.
			native.label = a_options.label.empty() ? nullptr : a_options.label.c_str();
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
			ui::detail::Record(a_field->Send(a_object, a_options, native, result), "field", a_field->id);
			return { result.changed != 0, result.completed != 0 };
		}

		// Declared before the entries: they read their defaults from it.
		T m_defaults{};
		std::vector<Entry> m_entries;
		detail::SectionItem* m_section{};
	};

	namespace detail
	{
		// For Client::AddPage, which declares every list in one call.
		struct FieldsAccess
		{
			template <class T>
			static void Declare(const Fields<T>& a_fields, const char* a_pageId, std::vector<DMUI_FieldDeclaration>& a_declarations)
			{
				a_fields.Declare(a_pageId, a_declarations);
			}
		};
	}
}
