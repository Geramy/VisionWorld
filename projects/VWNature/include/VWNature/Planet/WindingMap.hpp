#pragma once

#include <VWNature/Planet/LocalMap.hpp>
#include <VWNature/Planet/SpaceNoise.hpp>
#include <VWNature/Shape/Grid.hpp>
#include <VWShared/Globe/Vector.hpp>

#include <cstddef>

namespace vw::nature {

/// A local map on which straight lines of the land wind a little, and so the other way
/// round: water that runs straight from cell to cell of a grid on the map winds on the land.
/// How it winds depends on the place alone, so it is the same on all maps of a place.
class WindingMap {
public:
    WindingMap(const globe::Vector& middle, const SpaceNoise& noise) : flat_(middle), noise_(noise) {}

    /// For directions on the same side of the planet.
    [[nodiscard]] LocalMap::Place place_of(const globe::Vector& direction) const {
        return flat_.place_of(direction + wind(direction));
    }

    /// Where the points of a grid lie, with length 1 and right to a few centimetres. The first
    /// one is at x, z and they are `metres` apart.
    [[nodiscard]] Grid<globe::Vector> directions(double x, double z, std::size_t side, double metres) const;

private:
    [[nodiscard]] globe::Vector wind(const globe::Vector& direction) const;
    /// Begins to look at `beside`.
    [[nodiscard]] globe::Vector direction_at(double x, double z, const globe::Vector& beside) const;

    LocalMap flat_;
    SpaceNoise noise_;
};

}  // namespace vw::nature
