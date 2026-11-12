#pragma once

#include <DearModdingUI/UI.h>

#include <algorithm>

// A read-only, scrolling, monospace text block, and the text it shows.
//
//   dmui::TextLog g_log{ 5000 };
//   dmui::ui::TextViewState g_view;
//
//   g_log.Add("Loaded 12 plugins.");
//   g_log.Add("Error: missing master.", ui::Tone::kError);
//   ui::TextView("output", g_log, g_view, { .followTail = true });
//
// Both objects outlive the frame: keep them beside the page's other state.

namespace dmui
{
	// Lines of text with their starts and styled spans, kept in step for a text
	// view. Use it from the page function only; it has no lock.
	class TextLog
	{
	public:
		// Past a_maxLines the older half is dropped at once and the view keeps
		// the reader's place. Zero keeps every line.
		explicit TextLog(size_t a_maxLines = 0) noexcept :
			m_maxLines(a_maxLines) {}

		// Appends a_text as a line, or as one line per '\n' in it. A span's
		// offset is relative to a_text; spans are sorted and do not overlap.
		void Add(std::string_view a_text, std::span<const ui::TextSpan> a_spans = {})
		{
			if (std::exchange(m_hasLines, true))
			{
				m_text.push_back('\n');
				m_lineOffsets.push_back(m_text.size());
			}
			const auto start = m_text.size();
			m_text += a_text;
			for (auto at = a_text.find('\n'); at != std::string_view::npos; at = a_text.find('\n', at + 1))
				m_lineOffsets.push_back(start + at + 1);
			for (auto span : a_spans)
			{
				span.offset += start;
				m_spans.push_back(span);
			}
			++m_contentRevision;
			if (!a_spans.empty())
				++m_spanRevision;
			Trim();
		}

		// The whole of a_text in one tone.
		void Add(std::string_view a_text, ui::Tone a_tone)
		{
			const auto span = ui::MakeSpan(0, a_text.size(), { .tone = a_tone });
			Add(a_text, a_text.empty() ? std::span<const ui::TextSpan>{} : std::span{ &span, 1 });
		}

		void Clear() noexcept
		{
			m_firstLineNumber += LineCount();
			m_text.clear();
			m_spans.clear();
			m_lineOffsets.assign(1, 0);
			m_hasLines = false;
			++m_contentRevision;
			++m_spanRevision;
		}

		[[nodiscard]] const std::string& Text() const noexcept { return m_text; }
		[[nodiscard]] size_t LineCount() const noexcept { return m_hasLines ? m_lineOffsets.size() : 0; }
		// The byte each line starts at. An empty log holds one empty line.
		[[nodiscard]] std::span<const size_t> LineOffsets() const noexcept { return m_lineOffsets; }
		[[nodiscard]] std::span<const ui::TextSpan> Spans() const noexcept { return m_spans; }
		// How many lines were dropped or cleared before the first one kept.
		[[nodiscard]] uint64_t FirstLineNumber() const noexcept { return m_firstLineNumber; }
		// Each changes whenever the text, or the spans, change.
		[[nodiscard]] uint64_t ContentRevision() const noexcept { return m_contentRevision; }
		[[nodiscard]] uint64_t SpanRevision() const noexcept { return m_spanRevision; }

	private:
		void Trim()
		{
			if (m_maxLines == 0 || m_lineOffsets.size() <= m_maxLines)
				return;
			const auto keepIndex = m_lineOffsets.size() - (std::max)(m_maxLines / 2, size_t{ 1 });
			const auto keepFrom = m_lineOffsets[keepIndex];
			m_firstLineNumber += keepIndex;
			m_text.erase(0, keepFrom);
			// A span that began in a dropped line goes with it.
			std::erase_if(m_spans, [&](const ui::TextSpan& a_span) { return a_span.offset < keepFrom; });
			for (auto& span : m_spans)
				span.offset -= keepFrom;
			m_lineOffsets.erase(m_lineOffsets.begin(), m_lineOffsets.begin() + static_cast<std::ptrdiff_t>(keepIndex));
			for (auto& offset : m_lineOffsets)
				offset -= keepFrom;
			++m_spanRevision;
		}

		size_t m_maxLines;
		std::string m_text;
		std::vector<size_t> m_lineOffsets{ 0 };
		std::vector<ui::TextSpan> m_spans;
		uint64_t m_firstLineNumber{};
		uint64_t m_contentRevision{};
		uint64_t m_spanRevision{};
		bool m_hasLines{};
	};
}

namespace dmui::ui
{
	enum class TextViewScroll : uint32_t
	{
		kPageUp = DMUI_TEXT_VIEW_SCROLL_PAGE_UP,
		kPageDown = DMUI_TEXT_VIEW_SCROLL_PAGE_DOWN,
		kTop = DMUI_TEXT_VIEW_SCROLL_TOP,
		kBottom = DMUI_TEXT_VIEW_SCROLL_BOTTOM
	};

	// What one text view keeps between frames: where it is scrolled, and what
	// its last draw reported.
	class TextViewState
	{
	public:
		// Each request below is carried out once, by the next draw.
		void Scroll(TextViewScroll a_scroll) noexcept
		{
			m_native.scrollCommand = static_cast<DMUI_TextViewScrollCommand>(a_scroll);
		}
		// Scrolls a byte of the text into view.
		void Reveal(size_t a_byteOffset) noexcept { m_native.revealByteOffset = a_byteOffset; }
		// Marks one of TextViewOptions::matches as the current hit and scrolls
		// to it. Forgotten when the text or the matches change.
		void SelectMatch(size_t a_index, size_t a_byteOffset) noexcept
		{
			m_native.activeMatch = a_index;
			m_native.revealByteOffset = a_byteOffset;
		}

		[[nodiscard]] std::optional<size_t> ActiveMatch() const noexcept
		{
			return m_native.activeMatch == DMUI_TEXT_VIEW_NO_OFFSET ? std::nullopt : std::optional{ m_native.activeMatch };
		}
		// The view shows its end.
		[[nodiscard]] bool AtBottom() const noexcept { return m_native.atBottom != 0; }
		// The interactiveId of the span under the pointer, or clicked, in the
		// last draw.
		[[nodiscard]] std::optional<uint64_t> HoveredSpan() const noexcept { return Span(DMUI_TEXT_VIEW_EVENT_SPAN_HOVERED); }
		[[nodiscard]] std::optional<uint64_t> ClickedSpan() const noexcept { return Span(DMUI_TEXT_VIEW_EVENT_SPAN_CLICKED); }

		[[nodiscard]] DMUI_TextViewState* Native() noexcept { return &m_native; }

	private:
		[[nodiscard]] std::optional<uint64_t> Span(DMUI_TextViewEvents a_event) const noexcept
		{
			return (m_native.events & a_event) != 0 ? std::optional{ m_native.userId } : std::nullopt;
		}

		DMUI_TextViewState m_native{ [] {
			auto native = detail::Sized<DMUI_TextViewState>();
			native.activeMatch = DMUI_TEXT_VIEW_NO_OFFSET;
			native.revealByteOffset = DMUI_TEXT_VIEW_NO_OFFSET;
			native.spanIndex = DMUI_TEXT_VIEW_NO_OFFSET;
			return native;
		}() };
	};

	struct TextViewOptions
	{
		// Zero fills a Fill cell, or shows every line outside one.
		float heightUnits{};
		// Stays at the end only while it is scrolled to the end.
		bool followTail{};
		// The pointer selects text, and Ctrl+C copies it.
		bool selectable{};
		// Search hits to highlight: sorted byte offsets, each matchLength long.
		// Change matchRevision whenever they change.
		std::span<const size_t> matches;
		size_t matchLength{};
		uint64_t matchRevision{};
	};

	inline void TextView(CStr a_id, const TextLog& a_log, TextViewState& a_state, const TextViewOptions& a_options = {}) noexcept
	{
		auto native = detail::Sized<DMUI_TextViewDescriptor>();
		native.id = a_id.c_str();
		native.flags =
			(a_options.followTail ? DMUI_TEXT_VIEW_FOLLOW_TAIL : 0u) |
			(a_options.selectable ? DMUI_TEXT_VIEW_SELECTABLE : 0u);
		native.text = a_log.Text().c_str();
		native.textLength = a_log.Text().size();
		native.lineOffsets = a_log.LineOffsets().data();
		native.lineCount = static_cast<uint32_t>(a_log.LineOffsets().size());
		native.spans = a_log.Spans().data();
		native.spanCount = static_cast<uint32_t>(a_log.Spans().size());
		native.matchByteOffsets = a_options.matches.data();
		native.matchCount = static_cast<uint32_t>(a_options.matches.size());
		native.matchByteLength = a_options.matchLength;
		native.contentRevision = a_log.ContentRevision();
		native.spanRevision = a_log.SpanRevision();
		native.matchRevision = a_options.matchRevision;
		native.firstLineNumber = a_log.FirstLineNumber();
		native.heightUnits = a_options.heightUnits;
		detail::Record(checked::TextView(&native, a_state.Native()), "textView");
	}
}
