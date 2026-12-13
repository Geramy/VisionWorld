#pragma once

#include <VWLand/Areas/LandRules.hpp>
#include <VWShared/Land/CityGrid.hpp>

#include <gtest/gtest.h>

#include <optional>

namespace vw::land {

inline const CityGrid kCities;
inline constexpr PersonId kAnn{1};
inline constexpr PersonId kBob{2};
inline constexpr PersonId kCat{3};

/// Carries out what the rules allow, and checks the map after each change.
class LandFixture : public testing::Test {
protected:
    /// Empty when it went through.
    std::optional<Refusal> run(const Outcome<AreaChanges>& outcome) {
        if (!outcome) {
            return outcome.refusal();
        }
        map_.apply(*outcome);
        expect_whole_cities();
        return std::nullopt;
    }

    AreaId claim(PersonId by, const CityPlace& place = kCities.at(0, 0)) {
        EXPECT_EQ(run(rules_.claim({by, place, "City", {}, {}})), std::nullopt);
        return map_.ground_at(place)->areas().front()->city;
    }

    AreaId split(const LandOwner& by, AreaId area, const TileSet& piece) {
        EXPECT_EQ(run(rules_.split(by, area, piece)), std::nullopt);
        return AreaId{ids_.last()};
    }

    [[nodiscard]] const LandArea& area(AreaId id) const { return *map_.areas().find(id); }

    /// The area at metres from the corner of a city.
    [[nodiscard]] std::optional<AreaId> at(float x, float z,
                                           const CityPlace& place = kCities.at(0, 0)) const {
        const auto* found = map_.area_at(things::CityFrame{place}.on_ground(x, z));
        return found == nullptr ? std::nullopt : std::optional{found->id};
    }

    /// The areas of each city cover it once, and the table of tiles agrees.
    void expect_whole_cities() const {
        map_.cities().for_each([&](const City& city) {
            const auto& ground = *map_.ground_at(city.place);
            TileSet all;
            std::size_t tiles = 0;
            for (const auto* area : ground.areas()) {
                EXPECT_EQ(area, map_.areas().find(area->id));
                EXPECT_TRUE(area->tiles.is_wide_enough());
                all = all | area->tiles;
                tiles += area->tiles.size();
                area->tiles.for_each([&](const Tile& tile) { ASSERT_EQ(ground.at(tile), area); });
            }
            EXPECT_EQ(all, TileSet::whole_city());
            EXPECT_EQ(tiles, Tile::kPerCity);
        });
    }

    LandMap map_;
    IdSource ids_{0};
    LandRules rules_{map_, ids_};
};

}  // namespace vw::land
