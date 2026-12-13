#pragma once

#include <VWClientCore/Ownership/AreaOutline.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <span>
#include <vector>

namespace vw::client {

/// Lays the outline of a piece of land on the ground, in short steps that follow the hills.
class OutlineWalk {
public:
    static constexpr std::int32_t kStepMetres = 4;

    /// In metres from the origin that places are measured from.
    struct Step {
        wire::Vec3 from;
        wire::Vec3 to;
    };

    /// Leaves out where no land has arrived, and what is under water: seen from afar, a light
    /// on the sea is a line across it.
    template <typename Ground>
    [[nodiscard]] static std::vector<Step> of(std::span<const AreaOutline::Line> lines,
                                              const land::CityPlace& city, const Ground& ground,
                                              const wire::WorldPosition& origin) {
        const auto corner = offset_between(origin, {city.x, city.z, wire::Vec3{0, 0, 0}});
        std::vector<Step> steps;
        for (const auto& [from, to] : lines) {
            const auto metres = std::max(std::abs(to.x - from.x), std::abs(to.z - from.z));
            const auto count = metres / kStepMetres;
            const auto at = [&](std::int32_t step) {
                const auto x = from.x + (to.x - from.x) * step / count;
                const auto z = from.z + (to.z - from.z) * step / count;
                return point(ground, corner.x() + static_cast<float>(x),
                             corner.z() + static_cast<float>(z));
            };
            auto last = at(0);
            for (std::int32_t step = 1; step <= count; ++step) {
                const auto next = at(step);
                if (last.is_known && next.is_known && (last.is_dry || next.is_dry)) {
                    steps.push_back({last.place, next.place});
                }
                last = next;
            }
        }
        return steps;
    }

private:
    struct Point {
        wire::Vec3 place;
        bool is_known;
        bool is_dry;
    };

    template <typename Ground>
    [[nodiscard]] static Point point(const Ground& ground, float x, float z) {
        const auto under = ground.at(x, z);
        return {{x, under.height, z}, under.is_known, under.height > ground.water_at(x, z)};
    }
};

}  // namespace vw::client
