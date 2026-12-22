#pragma once

#include <array>
#include <concepts>
#include <cstddef>
#include <string_view>
#include <imgui.h>

namespace volk::overlay::draw {

template <class P>
concept point_like = requires(const P& p) {
    { p.x } -> std::convertible_to<float>;
    { p.y } -> std::convertible_to<float>;
};

template <class B>
concept bounds_like = requires(const B& b) {
    { b.min } -> point_like;
    { b.max } -> point_like;
};

template <point_like P>
[[nodiscard]] constexpr ImVec2 to_imvec2(const P& point) {
    return { static_cast<float>(point.x), static_cast<float>(point.y) };
}

struct ArrowShape {
    float radius{ 100.0f };
    float size{ 10.0f };
};

// angle is in radians, clockwise from straight up.
void direction_arrow(ImDrawList* draw_list, ImVec2 center, float angle, const ArrowShape& shape, ImU32 color);

enum class Side { Above, Below };

float label(ImDrawList* draw_list, ImVec2 anchor, std::string_view text, ImU32 color, Side side = Side::Above, ImU32 background = IM_COL32(0, 0, 0, 150));

void fill_bar(ImDrawList* draw_list, ImVec2 min, ImVec2 max, float fraction, ImU32 color, ImU32 background = 0);

void box(ImDrawList* draw_list, ImVec2 min, ImVec2 max, ImU32 color, float thickness = 1.0f);

template <bounds_like B>
void box(ImDrawList* draw_list, const B& bounds, ImU32 color, float thickness = 1.0f) {
    box(draw_list, to_imvec2(bounds.min), to_imvec2(bounds.max), color, thickness);
}

using BoxCorners = std::array<ImVec2, 8>;

void box_3d(ImDrawList* draw_list, const BoxCorners& corners, ImU32 color, float thickness = 1.0f);

template <point_like P>
void box_3d(ImDrawList* draw_list, const std::array<P, 8>& corners, ImU32 color, float thickness = 1.0f) {
    BoxCorners points;
    for (std::size_t i = 0; i < points.size(); ++i)
        points[i] = to_imvec2(corners[i]);
    box_3d(draw_list, points, color, thickness);
}

} // namespace volk::overlay::draw
