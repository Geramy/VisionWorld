#pragma once

#include <VWNature/Planet/Channels.hpp>
#include <VWNature/Planet/PlanSurface.hpp>
#include <VWNature/Planet/Rings.hpp>
#include <VWNature/Shape/Grid.hpp>
#include <VWShared/Globe/Vector.hpp>

#include <cstddef>
#include <cstdint>

namespace vw::nature {

/// How far it is to the border of an area, on a grid of `side` points.
class AreaBorder {
public:
    /// Every so many points it is worked out, and between them blended.
    static constexpr std::size_t kStride = 4;

    AreaBorder(const Rings& rings, const Channels& channels, const PlanSurface& surface, std::uint32_t area,
               std::size_t side, double cell_metres)
        : stride_metres_(static_cast<float>(cell_metres) * static_cast<float>(kStride)),
          rings_(rings),
          channels_(channels),
          surface_(surface),
          area_(area),
          inside_((side - 1) / kStride + 1) {}

    /// `direction_at` tells where the point x, z of the grid is.
    template <typename DirectionAt>
    void lay_out(const DirectionAt& direction_at) {
        for (std::size_t z = 0; z < inside_.side(); ++z) {
            for (std::size_t x = 0; x < inside_.side(); ++x) {
                inside_[inside_.index(x, z)] = measure(direction_at(x * kStride, z * kStride));
            }
        }
        unstretch();
    }

    /// Metres to the border. Below 0 outside.
    [[nodiscard]] float at(std::size_t x, std::size_t z) const;

private:
    /// Metres on the plan.
    [[nodiscard]] float measure(const globe::Vector& direction) const;
    /// Makes metres on the ground of them. The ground is bent, so one metre of it can be
    /// several on the plan.
    void unstretch();

    float stride_metres_;
    const Rings& rings_;
    const Channels& channels_;
    const PlanSurface& surface_;
    std::uint32_t area_;
    Grid<float> inside_;
};

}  // namespace vw::nature
