#pragma once

#include <string_view>
#include <imgui.h>

namespace volk::overlay::draw {

struct ArrowShape {
    float radius{ 100.0f };
    float size{ 10.0f };
};

// angle is in radians, clockwise from straight up.
void direction_arrow(ImDrawList* draw_list, ImVec2 center, float angle, const ArrowShape& shape, ImU32 color);

enum class Side { Above, Below };

float label(ImDrawList* draw_list, ImVec2 anchor, std::string_view text, ImU32 color, Side side = Side::Above, ImU32 background = IM_COL32(0, 0, 0, 150));

void fill_bar(ImDrawList* draw_list, ImVec2 min, ImVec2 max, float fraction, ImU32 color, ImU32 background = 0);

} // namespace volk::overlay::draw
