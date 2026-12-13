#pragma once

#include <VWScanCore/Pack/Pixels.hpp>

#include <algorithm>
#include <cstddef>

namespace vw::scan {

/// Roughness, shade and share of metal in one picture. Files keep roughness in green and metal
/// in blue of one, and shade in red of the same or of another.
struct MixedPicture {
    /// Either may be without points.
    [[nodiscard]] static Pixels of(const Pixels& surface, const Pixels& shade) {
        const auto& larger = surface.points.size() >= shade.points.size() ? surface : shade;
        Pixels made{larger.width, larger.height, {}};
        made.points.reserve(larger.points.size());
        for (std::uint32_t y = 0; y < made.height; ++y) {
            for (std::uint32_t x = 0; x < made.width; ++x) {
                const auto same_spot = [&](const Pixels& from) {
                    const auto row = std::size_t{y} * from.height / made.height;
                    const auto column = std::size_t{x} * from.width / made.width;
                    return from.points[row * from.width + column];
                };
                std::array<std::uint8_t, 4> point{255, 255, 255, 255};
                if (!surface.points.empty()) {
                    const auto found = same_spot(surface);
                    point[0] = found[1];
                    point[2] = found[2];
                }
                if (!shade.points.empty()) {
                    point[1] = same_spot(shade)[0];
                }
                made.points.push_back(point);
            }
        }
        return made;
    }
};

}  // namespace vw::scan
