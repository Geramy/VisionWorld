#pragma once

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Land/CityGrid.hpp>

#include <cstdint>

namespace vw::bot {

/// Where the cities lie that the speed test fills a world with.
struct SpeedTowns {
    /// Around the start, which is in the middle of the one in column and row 0.
    static inline const land::CityGrid kNear;

    /// Far away from the bots, a hundred in each row. A little apart, as the ball makes the
    /// rows run together.
    [[nodiscard]] static land::CityPlace far(std::int32_t number) { return in_rows(0, 100, number); }
    /// Where nobody has one yet, for those who claim one.
    [[nodiscard]] static land::CityPlace unclaimed(std::int32_t number) {
        return in_rows(200'000, 200, number);
    }
    /// In the middle of the first far ones.
    [[nodiscard]] static wire::WorldPosition view() { return position_of(far(1'050).middle); }

private:
    [[nodiscard]] static land::CityPlace in_rows(float south, std::int32_t in_row, std::int32_t number) {
        constexpr auto kApartMetres = 1'100.0F;
        const auto column = static_cast<float>(number % in_row - in_row / 2);
        const auto row = static_cast<float>(number / in_row);
        const auto middle = position_of(globe::Place::above({0.0, 0.0, -1.0}, 0.0));
        return land::CityPlace::facing_north(moved_by(
            moved_by(middle, {0.0F, 0.0F, south + row * kApartMetres}), {column * kApartMetres, 0.0F, 0.0F}));
    }
};

}  // namespace vw::bot
