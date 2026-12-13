#pragma once

#include <VWShared/Land/CityPlace.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <cstdint>

namespace vw::land {

/// Cities side by side in rows and columns around a first one, as whoever plans a whole
/// country of them lays them out. For up to ten in a direction they close up; further out
/// the ball makes the rows run together.
class CityGrid {
public:
    /// Around the place where longitude 0 meets the equator.
    CityGrid() : CityGrid(CityPlace{.middle = globe::Place::above({0, 0, 1}, 0), .ahead = {0, 1 << 30, 0}}) {}
    explicit CityGrid(const CityPlace& first) : first_(first) {}

    /// `column` cities along x from the first one and `row` along z.
    [[nodiscard]] CityPlace at(std::int32_t column, std::int32_t row) const {
        const auto frame = first_.frame();
        const auto metres = static_cast<double>(CityPlace::kSizeMetres);
        return CityPlace::in(frame.carried_to(first_.middle.moved(
            frame.right() * (column * metres) + frame.back() * (row * metres), 0.0)));
    }

    /// Metres from the corner of that city, and from the level of the sea.
    [[nodiscard]] wire::WorldPosition place(std::int32_t column, std::int32_t row,
                                            const avatar::Vector3& metres) const {
        return things::CityFrame{at(column, row)}.on_ground(metres.x, metres.z, metres.y);
    }

private:
    CityPlace first_;
};

}  // namespace vw::land
