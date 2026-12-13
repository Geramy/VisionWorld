#pragma once

#include <VWBot/Town/Carpenter.hpp>
#include <VWBot/Town/TownGround.hpp>
#include <VWBot/Town/TownHouses.hpp>
#include <VWBot/Town/TownPiece.hpp>

#include <cstddef>
#include <vector>

namespace vw::bot {

/// A small town for real people: a gate towards the start, streets with lanterns, houses that one
/// can walk into, a square with a fountain and a market, gardens, and a place to look at the sea.
///
/// Every piece is worked out here in metres in a city, with x to the east and z to the south, so the
/// same land always gives the same town. It keeps to the limits that everybody has.
class TownPlan {
public:
    /// All that stands in this part of the city belongs to the town.
    static constexpr TownGround::Field kGround{0.0F, 400.0F, 256.0F, 624.0F};
    /// Where one arrives: before the gate, looking east into the main street.
    static constexpr float kArrivalX = 4.0F;
    static constexpr float kMainStreetZ = 512.0F;

    [[nodiscard]] static TownPieces make(const TownGround::Land& land);

private:
    explicit TownPlan(const TownGround::Land& land) : ground_(land) {}

    void add_streets();
    void add_houses();
    void add_square();
    void add_lookout();
    void add_lanterns();
    void add_shelves();
    void add_trees();
    void add_house(const TownHouses::House& house);

    [[nodiscard]] Carpenter on_ground(float x, float z, float yaw = 0.0F);
    [[nodiscard]] Carpenter on_floor(const TownHouses::House& house);
    /// A little above the highest land below it.
    [[nodiscard]] float floor_of(const TownHouses::House& house) const;
    /// Nothing that grows there would stand in anything, or in anybody's way.
    [[nodiscard]] bool is_free(float x, float z, float around) const;
    /// For so many more things, as a square of 32 m holds only 100.
    [[nodiscard]] bool has_room(float x, float z, std::size_t things) const;

    TownGround ground_;
    TownPieces pieces_;
    /// Where houses and streets are.
    std::vector<TownGround::Field> taken_;
};

}  // namespace vw::bot
