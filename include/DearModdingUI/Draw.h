#pragma once

#include <DearModdingUI/UI.h>

#include <cstddef>
#include <cstring>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

// Drawing shapes: one ui::Draw call collects them and sends them to the host
// together. Positions are screen pixels, usually inside a ui::Canvas, and
// colors are packed 0xRRGGBBAA, usually from ui::Theme().
//
//   const auto area = ui::Canvas("graph", { .heightUnits = 8 });
//   ui::Draw([&](ui::Shapes& a_shapes) {
//       a_shapes.RectFilled(area.min, area.max, ui::Theme().rowAlt, 4);
//   });

namespace dmui::ui
{
	namespace detail
	{
		struct ShapesAccess;

		// Kept between Draw calls so drawing every frame does not allocate.
		inline thread_local std::vector<uint64_t> spareShapeWords;
	}

	struct ShapeImageOptions
	{
		// The part of the image to show, as fractions of it.
		Vec2 uv0{ 0.0f, 0.0f };
		Vec2 uv1{ 1.0f, 1.0f };
		// Packed 0xRRGGBBAA; zero is no tint.
		uint32_t tint{};
	};

	// The shapes of one ui::Draw call, in the order they are drawn.
	class Shapes
	{
	public:
		void Line(Vec2 a_from, Vec2 a_to, uint32_t a_color, float a_thickness = 1.0f)
		{
			auto shape = Command<DMUI_DrawLine>(DMUI_DRAW_LINE);
			shape.p1 = a_from;
			shape.p2 = a_to;
			shape.color = a_color;
			shape.thickness = a_thickness;
			Append(shape);
		}

		void Rect(Vec2 a_min, Vec2 a_max, uint32_t a_color, float a_rounding = 0.0f, float a_thickness = 1.0f)
		{
			AppendRect(DMUI_DRAW_RECT, a_min, a_max, a_color, a_rounding, a_thickness);
		}

		void RectFilled(Vec2 a_min, Vec2 a_max, uint32_t a_color, float a_rounding = 0.0f)
		{
			AppendRect(DMUI_DRAW_RECT_FILLED, a_min, a_max, a_color, a_rounding, 0.0f);
		}

		void Circle(Vec2 a_center, float a_radius, uint32_t a_color, float a_thickness = 1.0f)
		{
			AppendCircle(DMUI_DRAW_CIRCLE, a_center, a_radius, a_color, a_thickness);
		}

		void CircleFilled(Vec2 a_center, float a_radius, uint32_t a_color)
		{
			AppendCircle(DMUI_DRAW_CIRCLE_FILLED, a_center, a_radius, a_color, 0.0f);
		}

		void Triangle(Vec2 a_first, Vec2 a_second, Vec2 a_third, uint32_t a_color, float a_thickness = 1.0f)
		{
			AppendTriangle(DMUI_DRAW_TRIANGLE, a_first, a_second, a_third, a_color, a_thickness);
		}

		void TriangleFilled(Vec2 a_first, Vec2 a_second, Vec2 a_third, uint32_t a_color)
		{
			AppendTriangle(DMUI_DRAW_TRIANGLE_FILLED, a_first, a_second, a_third, a_color, 0.0f);
		}

		// A cubic curve from a_from to a_to, bent toward the two control
		// points.
		void Bezier(Vec2 a_from, Vec2 a_control1, Vec2 a_control2, Vec2 a_to, uint32_t a_color, float a_thickness = 1.0f)
		{
			auto shape = Command<DMUI_DrawBezier>(DMUI_DRAW_BEZIER);
			shape.p1 = a_from;
			shape.p2 = a_control1;
			shape.p3 = a_control2;
			shape.p4 = a_to;
			shape.color = a_color;
			shape.thickness = a_thickness;
			Append(shape);
		}

		// At most DMUI_DRAW_MAX_POINTS points, as for PolygonFilled.
		void Polyline(std::span<const Vec2> a_points, uint32_t a_color, float a_thickness = 1.0f, bool a_closed = false)
		{
			AppendPath(DMUI_DRAW_POLYLINE, a_points, a_color, a_thickness, a_closed);
		}

		// May be concave.
		void PolygonFilled(std::span<const Vec2> a_points, uint32_t a_color)
		{
			AppendPath(DMUI_DRAW_POLYGON_FILLED, a_points, a_color, 0.0f, true);
		}

		// A font size of zero is the current size.
		void Text(Vec2 a_position, uint32_t a_color, std::string_view a_text, float a_fontSize = 0.0f)
		{
			auto shape = Command<DMUI_DrawText>(DMUI_DRAW_TEXT);
			shape.position = a_position;
			shape.color = a_color;
			shape.fontSize = a_fontSize;
			shape.textLength = static_cast<uint32_t>(a_text.size());
			Append(shape, a_text.data(), a_text.size());
		}

		void Image(ImageHandle a_image, Vec2 a_min, Vec2 a_max, const ShapeImageOptions& a_options = {})
		{
			auto shape = Command<DMUI_DrawImage>(DMUI_DRAW_IMAGE);
			shape.image = a_image.value;
			shape.min = a_min;
			shape.max = a_max;
			shape.uv0 = a_options.uv0;
			shape.uv1 = a_options.uv1;
			shape.tint = a_options.tint;
			Append(shape);
		}

		// Limits what follows to a rectangle, inside the current limit by
		// default.
		// Every PushClip needs its PopClip before the Draw call ends.
		void PushClip(Vec2 a_min, Vec2 a_max, bool a_insideCurrent = true)
		{
			auto shape = Command<DMUI_DrawPushClip>(DMUI_DRAW_PUSH_CLIP);
			shape.min = a_min;
			shape.max = a_max;
			shape.intersectWithCurrent = a_insideCurrent ? 1u : 0u;
			Append(shape);
		}

		void PopClip()
		{
			Append(DMUI_DrawCommand{ DMUI_DRAW_POP_CLIP, 0u });
		}

	private:
		friend struct detail::ShapesAccess;

		template <class T>
		[[nodiscard]] static T Command(DMUI_DrawCommandKind a_kind) noexcept
		{
			T shape{};
			shape.command.kind = a_kind;
			return shape;
		}

		// Copies the command and any trailing bytes, padded to the next 8
		// bytes.
		template <class T>
		void Append(const T& a_shape, const void* a_trailing = nullptr, size_t a_trailingBytes = 0)
		{
			const auto words = (sizeof(T) + a_trailingBytes + 7u) / 8u;
			const auto size = static_cast<uint32_t>(words * 8u);
			const auto start = m_words.size();
			m_words.resize(start + words);
			auto* const target = reinterpret_cast<char*>(m_words.data() + start);
			std::memcpy(target, &a_shape, sizeof(T));
			// Every command begins with the shared header.
			std::memcpy(target + offsetof(DMUI_DrawCommand, size), &size, sizeof(size));
			if (a_trailingBytes != 0)
				std::memcpy(target + sizeof(T), a_trailing, a_trailingBytes);
		}

		void AppendRect(DMUI_DrawCommandKind a_kind, Vec2 a_min, Vec2 a_max, uint32_t a_color, float a_rounding, float a_thickness)
		{
			auto shape = Command<DMUI_DrawRect>(a_kind);
			shape.min = a_min;
			shape.max = a_max;
			shape.color = a_color;
			shape.rounding = a_rounding;
			shape.thickness = a_thickness;
			Append(shape);
		}

		void AppendCircle(DMUI_DrawCommandKind a_kind, Vec2 a_center, float a_radius, uint32_t a_color, float a_thickness)
		{
			auto shape = Command<DMUI_DrawCircle>(a_kind);
			shape.center = a_center;
			shape.radius = a_radius;
			shape.color = a_color;
			shape.thickness = a_thickness;
			Append(shape);
		}

		void AppendTriangle(DMUI_DrawCommandKind a_kind, Vec2 a_first, Vec2 a_second, Vec2 a_third, uint32_t a_color, float a_thickness)
		{
			auto shape = Command<DMUI_DrawTriangle>(a_kind);
			shape.p1 = a_first;
			shape.p2 = a_second;
			shape.p3 = a_third;
			shape.color = a_color;
			shape.thickness = a_thickness;
			Append(shape);
		}

		void AppendPath(DMUI_DrawCommandKind a_kind, std::span<const Vec2> a_points, uint32_t a_color, float a_thickness, bool a_closed)
		{
			auto shape = Command<DMUI_DrawPath>(a_kind);
			shape.color = a_color;
			shape.thickness = a_thickness;
			shape.closed = a_closed ? 1u : 0u;
			shape.pointCount = static_cast<uint32_t>(a_points.size());
			Append(shape, a_points.data(), a_points.size_bytes());
		}

		// 64-bit words, so the buffer the host reads is 8-byte aligned.
		std::vector<uint64_t> m_words;
	};

	namespace detail
	{
		struct ShapesAccess
		{
			[[nodiscard]] static std::vector<uint64_t>& Words(Shapes& a_shapes) noexcept { return a_shapes.m_words; }
		};
	}

	// Runs a_fill, then sends its shapes to the host as one call. kWindow draws
	// in the window current at this line, clipped to it; kForeground and
	// kBackground draw over and under everything on screen.
	template <class Fill>
	void Draw(Fill&& a_fill, DrawTarget a_target = DrawTarget::kWindow)
	{
		Shapes shapes;
		auto& words = detail::ShapesAccess::Words(shapes);
		words = std::move(detail::spareShapeWords);
		words.clear();
		std::forward<Fill>(a_fill)(shapes);
		if (!words.empty())
		{
			detail::Record(
				checked::Draw(static_cast<DMUI_DrawTarget>(a_target), words.data(), words.size() * 8u),
				"draw");
		}
		detail::spareShapeWords = std::move(words);
	}
}
