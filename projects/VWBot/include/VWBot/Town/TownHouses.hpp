#pragma once

#include <VWBot/Town/HousePlan.hpp>
#include <VWBot/Town/TownGround.hpp>

#include <array>
#include <numbers>

namespace vw::bot {

/// Which houses stand where. No square of 32 m has room for more than two of them.
struct TownHouses {
    struct House {
        /// The middle, in metres of the city.
        float x;
        float z;
        /// Where the front looks: 0 for south.
        float yaw;
        HousePlan plan;

        [[nodiscard]] bool looks_sideways() const { return yaw == kEast || yaw == kWest; }
        /// What its foundation covers.
        [[nodiscard]] TownGround::Field field() const {
            const auto wide = plan.wide + 0.3F;
            const auto deep = plan.deep + 0.3F;
            return looks_sideways() ? TownGround::Field::around(x, z, deep, wide) : TownGround::Field::around(x, z, wide, deep);
        }
    };

    static constexpr float kSouth = 0.0F;
    static constexpr auto kNorth = std::numbers::pi_v<float>;
    static constexpr auto kEast = std::numbers::pi_v<float> / 2.0F;
    static constexpr auto kWest = -std::numbers::pi_v<float> / 2.0F;

    static const std::array<House, 31> kAll;

    /// Each takes a look from here, so that no two beside each other are alike.
    static constexpr std::array<std::uint32_t, 7> kWalls{0xF2'D0'8E, 0xFB'EE'D6, 0xEE'A8'7C, 0xE9'C4'66,
                                                         0xB9'D0'A8, 0xF0'BE'B4, 0x9F'C0'D8};
    static constexpr std::array<std::uint32_t, 4> kRoofs{0xA8'4F'36, 0x8C'43'33, 0xB5'65'3F, 0x5E'62'68};
    static constexpr std::array<std::uint32_t, 5> kPaints{0x3F'6E'7A, 0x55'7A'4B, 0x8A'3B'34, 0x35'56'7D, 0xB0'83'3A};
};

namespace town_houses {

inline constexpr HousePlan kCottage{.wide = 8.0F, .deep = 7.0F};
inline constexpr HousePlan kTurnedCottage{.wide = 8.4F, .deep = 7.4F, .is_mirrored = true};
inline constexpr HousePlan kTall{.wide = 9.0F, .deep = 7.6F, .has_upper_floor = true};
inline constexpr HousePlan kTurnedTall{.wide = 9.4F, .deep = 7.6F, .has_upper_floor = true, .is_mirrored = true};
inline constexpr HousePlan kShop{.wide = 9.4F, .deep = 8.0F, .has_upper_floor = true, .use = HousePlan::Use::Shop};
inline constexpr HousePlan kCafe{.wide = 10.0F, .deep = 8.0F, .has_upper_floor = true, .is_mirrored = true, .use = HousePlan::Use::Cafe};

}  // namespace town_houses

inline constexpr std::array<TownHouses::House, 31> TownHouses::kAll = [] {
    using namespace town_houses;
    return std::array<House, 31>{{
        // North of the main street.
        {15.5F, 502.6F, kSouth, kCottage},
        {26.5F, 502.0F, kSouth, kTurnedCottage},
        {46.0F, 502.2F, kSouth, kTall},
        {74.5F, 502.4F, kSouth, kTurnedCottage},
        {87.0F, 502.6F, kSouth, kCottage},
        {103.5F, 502.0F, kEast, kCafe},
        {152.5F, 502.0F, kWest, kShop},
        {168.5F, 502.6F, kSouth, kCottage},
        {181.0F, 502.2F, kSouth, kTurnedCottage},
        {207.0F, 502.0F, kSouth, kTurnedTall},
        // South of it.
        {20.0F, 521.8F, kNorth, kTurnedTall},
        {39.0F, 521.4F, kNorth, kCottage},
        {51.5F, 521.6F, kNorth, kTurnedCottage},
        {80.0F, 522.0F, kNorth, kShop},
        {103.5F, 522.0F, kEast, kTall},
        {152.5F, 522.0F, kWest, kTurnedTall},
        {176.0F, 521.8F, kNorth, kTall},
        {202.5F, 521.4F, kNorth, kTurnedCottage},
        {215.0F, 521.6F, kNorth, kCottage},
        // The lane in the north.
        {79.0F, 439.6F, kSouth, kCottage},
        {108.0F, 439.4F, kSouth, kTall},
        {145.0F, 439.6F, kSouth, kTurnedCottage},
        {177.0F, 439.4F, kSouth, kCottage},
        {92.0F, 456.4F, kNorth, kTurnedCottage},
        {163.0F, 456.4F, kNorth, kTall},
        // The lane in the south.
        {77.0F, 584.6F, kNorth, kTurnedTall},
        {110.0F, 584.4F, kNorth, kCottage},
        {147.0F, 584.6F, kNorth, kTall},
        {179.0F, 584.4F, kNorth, kTurnedCottage},
        {94.0F, 567.6F, kSouth, kCottage},
        {165.0F, 567.6F, kSouth, kTurnedCottage},
    }};
}();

}  // namespace vw::bot
