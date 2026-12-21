#pragma once

#include <imgui.h>

namespace volk::overlay::draw {

struct ArrowShape {
    float radius{ 100.0f };
    float size{ 10.0f };
};

// angle is in radians, clockwise from straight up.
void direction_arrow(ImDrawList* draw_list, ImVec2 center, float angle, const ArrowShape& shape, ImU32 color);

} // namespace volk::overlay::draw
