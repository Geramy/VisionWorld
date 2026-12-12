#pragma once

#include <VWShared/Land/CityPlan.hpp>
#include <VWShared/Land/TileSet.hpp>

#include <cstdint>
#include <vector>

namespace vw::client {

/// The squares around a place that can become parcels of their own.
class ParcelCuts {
public:
    struct Cut {
        std::int32_t metres = 0;
        land::TileSet piece;
    };

    /// From the smallest to the largest. Each lies on a grid of its own size, so that pieces
    /// cut one after the other fit together. The server has the last word.
    [[nodiscard]] static std::vector<Cut> around(const land::CityPlan& city,
                                                 const land::Tile& place);
};

}  // namespace vw::client
