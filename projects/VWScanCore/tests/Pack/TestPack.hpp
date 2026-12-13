#pragma once

#include <VWScanCore/Model/Model.hpp>
#include <VWScanCore/Pack/Pixels.hpp>

#include <array>
#include <cstdint>
#include <utility>
#include <vector>

namespace vw::scan {

/// Squares of `metres`, each with a material of its own, that show the part of their picture
/// from `low` to `high`.
inline Model squares(std::size_t count, float metres, float low = 0.0F, float high = 1.0F) {
    Model model;
    auto& level = model.levels.emplace_back();
    for (std::uint32_t i = 0; i < count; ++i) {
        const auto first = static_cast<std::uint32_t>(level.points.size());
        for (const auto& [x, y] : {std::pair{0.0F, 0.0F}, {1.0F, 0.0F}, {1.0F, 1.0F}, {0.0F, 1.0F}}) {
            level.points.push_back({x * metres, y * metres, static_cast<float>(i)});
            level.normals.push_back({0, 0, 1});
            level.picture_places.push_back({low + x * (high - low), high - y * (high - low)});
        }
        level.parts.push_back({level.corners.size(), 6, i});
        for (const std::uint32_t corner : {0U, 1U, 2U, 0U, 2U, 3U}) {
            level.corners.push_back(first + corner);
        }
        model.materials.push_back({.color_picture = i});
    }
    return model;
}

inline std::vector<Pixels> plain(std::size_t count, std::uint32_t side, std::uint8_t solid = 255) {
    std::vector<Pixels> pictures;
    for (std::size_t i = 0; i < count; ++i) {
        pictures.push_back({side, side, std::vector(std::size_t{side} * side,
                                                    std::array<std::uint8_t, 4>{static_cast<std::uint8_t>(10 * i + 5), 90, 0, solid})});
    }
    return pictures;
}

}  // namespace vw::scan
