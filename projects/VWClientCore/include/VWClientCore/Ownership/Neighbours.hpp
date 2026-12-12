#pragma once

#include <VWShared/Land/CityPlan.hpp>

#include <cstdint>
#include <vector>

namespace vw::client {

/// The pieces of land that touch another one and can be joined with it.
class Neighbours {
public:
    enum class Side : std::uint8_t { North, East, South, West };

    struct One {
        AreaId area{};
        /// Where most of the common border is.
        Side side = Side::North;
    };

    /// Those with the same owner and the same use. North is towards -z.
    [[nodiscard]] static std::vector<One> to_join(const land::CityPlan& city, AreaId area);
};

}  // namespace vw::client
