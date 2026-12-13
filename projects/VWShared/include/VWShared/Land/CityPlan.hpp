#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Land/CityPlace.hpp>
#include <VWShared/Land/LandOwner.hpp>
#include <VWShared/Land/Tile.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace vw::land {

/// Who owns what in a city, as everyone may see it.
struct CityPlan {
    static constexpr std::size_t kMaxAreas = 1'024;
    /// The server tells about the cities with middles as near as this: all that lie at least
    /// in part within 1400 m.
    static constexpr double kToldWithinMetres = 2'200.0;

    struct Owner {
        [[nodiscard]] bool operator==(const Owner&) const = default;

        LandOwner who;
        /// Empty when it is not known.
        std::string name;
    };

    struct Area {
        [[nodiscard]] bool operator==(const Area&) const = default;

        AreaId id{};
        /// Where they are in `owners`.
        std::optional<std::uint16_t> owner;
        bool is_road = false;
    };

    [[nodiscard]] bool is_claimed() const { return !areas.empty(); }
    /// Only for a claimed city.
    [[nodiscard]] const Area& at(const Tile& tile) const {
        return areas.size() == 1 ? areas.front() : areas[tiles[tile.index()]];
    }
    [[nodiscard]] const Owner* owner_of(const Area& area) const {
        return area.owner ? &owners[*area.owner] : nullptr;
    }
    [[nodiscard]] bool operator==(const CityPlan&) const = default;

    CityPlace place;
    AreaId city{};
    std::string name;
    std::vector<Area> areas;
    std::vector<Owner> owners;
    /// Where the area of each tile is in `areas`, by `Tile::index`. Empty when there is
    /// one area only.
    std::vector<std::uint16_t> tiles;
};

}  // namespace vw::land
