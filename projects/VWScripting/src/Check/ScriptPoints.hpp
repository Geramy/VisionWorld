#pragma once

#include <algorithm>
#include <array>
#include <string_view>

namespace vw::scripting::detail {

inline constexpr std::array<std::string_view, 43> kBodyPoints = {
    "head_top",         "forehead",          "face",              "left_ear",
    "right_ear",        "mouth",             "neck",              "chest",
    "upper_back",       "lower_back",        "waist_front",       "waist_back",
    "left_shoulder",    "right_shoulder",    "left_upper_arm",    "right_upper_arm",
    "left_wrist",       "right_wrist",       "left_hand",         "right_hand",
    "left_thumb_tip",   "right_thumb_tip",   "left_index_tip",    "right_index_tip",
    "left_middle_tip",  "right_middle_tip",  "left_ring_tip",     "right_ring_tip",
    "left_little_tip",  "right_little_tip",  "left_ring_finger",  "right_ring_finger",
    "left_hip",         "right_hip",         "left_thigh",        "right_thigh",
    "left_ankle",       "right_ankle",       "left_foot",         "right_foot",
    "seat",             "name_tag",          "body_center",
};

inline constexpr std::array<std::string_view, 8> kHudPoints = {
    "top_left", "top_center", "top_right", "left", "right", "bottom_left", "bottom_center", "bottom_right",
};

[[nodiscard]] inline bool is_body_point(std::string_view name) {
    return std::ranges::find(kBodyPoints, name) != kBodyPoints.end();
}

[[nodiscard]] inline bool is_hud_point(std::string_view name) {
    return std::ranges::find(kHudPoints, name) != kHudPoints.end();
}

}  // namespace vw::scripting::detail
