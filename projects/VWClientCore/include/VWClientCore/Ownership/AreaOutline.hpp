#pragma once

#include <VWShared/Land/CityPlan.hpp>
#include <VWShared/Land/TileSet.hpp>

#include <cstdint>
#include <optional>
#include <vector>

namespace vw::client {

/// Where a piece of land ends, as straight lines on the grid of tiles.
class AreaOutline {
public:
    /// In metres from the corner of the city with the lowest x and z.
    struct Corner {
        [[nodiscard]] bool operator==(const Corner&) const = default;
        std::int32_t x = 0;
        std::int32_t z = 0;
    };
    struct Line {
        [[nodiscard]] bool operator==(const Line&) const = default;
        Corner from;
        Corner to;
    };

    [[nodiscard]] static std::vector<Line> of(const land::TileSet& tiles);
    /// `area` is empty for the whole city.
    [[nodiscard]] static std::vector<Line> of(const land::CityPlan& city,
                                              const std::optional<AreaId>& area);
};

}  // namespace vw::client
