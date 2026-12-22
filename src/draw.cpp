#include "include/VolkDMAOverlay/draw.hh"
#include <algorithm>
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

float label(ImDrawList* draw_list, ImVec2 anchor, std::string_view text, ImU32 color, Side side, ImU32 background) {
    constexpr float padding = 2.0f;

    const char* begin = text.data();
    const char* end = begin + text.size();
    const ImVec2 size = ImGui::CalcTextSize(begin, end);
    const ImVec2 position{ anchor.x - size.x * 0.5f, side == Side::Above ? anchor.y - size.y : anchor.y };

    if (background & IM_COL32_A_MASK)
        draw_list->AddRectFilled({ position.x - padding, position.y - padding }, { position.x + size.x + padding, position.y + size.y + padding }, background);
    draw_list->AddText(position, color, begin, end);

    return side == Side::Above ? position.y - padding : position.y + size.y + padding;
}

void fill_bar(ImDrawList* draw_list, ImVec2 min, ImVec2 max, float fraction, ImU32 color, ImU32 background) {
    if (background & IM_COL32_A_MASK)
        draw_list->AddRectFilled(min, max, background);
    const float filled = (max.y - min.y) * std::clamp(fraction, 0.0f, 1.0f);
    draw_list->AddRectFilled({ min.x, max.y - filled }, max, color);
}

void box(ImDrawList* draw_list, ImVec2 min, ImVec2 max, ImU32 color, float thickness) {
    draw_list->AddRect(min, max, color, 0.0f, 0, thickness);
}

void box_3d(ImDrawList* draw_list, const BoxCorners& corners, ImU32 color, float thickness) {
    for (std::size_t i = 0; i < corners.size(); ++i) {
        for (const std::size_t axis : { 1, 2, 4 }) {
            if (!(i & axis))
                draw_list->AddLine(corners[i], corners[i | axis], color, thickness);
        }
    }
}

} // namespace volk::overlay::draw
