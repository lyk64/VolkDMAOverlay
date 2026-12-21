#include "include/VolkDMAOverlay/draw.hh"
#include <cmath>

namespace volk::overlay::draw {

void direction_arrow(ImDrawList* draw_list, ImVec2 center, float angle, const ArrowShape& shape, ImU32 color) {
    constexpr float back_offset = 0.55f;
    constexpr float half_width = 0.75f;

    const ImVec2 direction{ std::sin(angle), -std::cos(angle) };
    const ImVec2 side{ -direction.y, direction.x };
    const float back_length = shape.size * back_offset;
    const float side_length = shape.size * half_width;

    const ImVec2 base{ center.x + direction.x * shape.radius, center.y + direction.y * shape.radius };
    const ImVec2 tip{ base.x + direction.x * shape.size, base.y + direction.y * shape.size };
    const ImVec2 back{ base.x - direction.x * back_length, base.y - direction.y * back_length };
    const ImVec2 left{ back.x + side.x * side_length, back.y + side.y * side_length };
    const ImVec2 right{ back.x - side.x * side_length, back.y - side.y * side_length };

    draw_list->AddTriangleFilled(tip, left, right, color);
}

} // namespace volk::overlay::draw
