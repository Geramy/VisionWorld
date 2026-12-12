#pragma once

#include <VWShared/Land/CityPlan.hpp>
#include <VWShared/Land/TileSet.hpp>

#include <initializer_list>

namespace vw::client {

/// A city of Ann, with parcels in it.
class DividedCity {
public:
    static constexpr AreaId kCity{1};

    struct Parcel {
        AreaId id{};
        land::TileSet tiles;
        std::uint16_t owner = 0;
        bool is_road = false;
    };

    [[nodiscard]] static land::CityPlan with(std::initializer_list<Parcel> parcels) {
        land::CityPlan city;
        city.city = kCity;
        city.owners = {{PersonId{7}, "Ann"}, {PersonId{8}, "Bob"}};
        city.areas = {{.id = kCity, .owner = std::uint16_t{0}}};
        if (parcels.size() > 0) {
            city.tiles.assign(land::Tile::kPerCity, 0);
        }
        for (const auto& parcel : parcels) {
            const auto number = static_cast<std::uint16_t>(city.areas.size());
            city.areas.push_back({parcel.id, parcel.owner, parcel.is_road});
            parcel.tiles.for_each([&](const auto& tile) { city.tiles[tile.index()] = number; });
        }
        return city;
    }
};

}  // namespace vw::client
