#pragma once

#include "Dice.hpp"

#include <VWShared/Globe/Vector.hpp>

#include <cstdint>
#include <vector>

namespace vw::planet_maker {

/// The plates that the crust of the planet is broken into, and the continents on them.
/// Mountains rise where plates meet, chains of islands where one dives below another.
class Plates {
public:
    explicit Plates(const Dice& dice);

    struct Lie {
        /// Grows from the open sea over the coast to the middle of a continent.
        double crust = 0.0;
        /// The following go from 0 to about 1.5: mountains, high land around them, islands
        /// along a trench, and a cleft where plates part.
        double belt = 0.0;
        double high = 0.0;
        double arc = 0.0;
        double rift = 0.0;
    };
    [[nodiscard]] Lie lie(const globe::Vector& direction) const;

    /// A mountain from hot rock below a plate. They stand in rows, the newest the largest.
    struct HotSpot {
        globe::Vector middle;
        /// As a share of the planet's radius.
        double radius = 0.0;
        double metres = 0.0;
    };
    [[nodiscard]] const std::vector<HotSpot>& hot_spots() const { return hot_spots_; }

private:
    struct Plate {
        globe::Vector middle;
        /// The axis it turns around, as long as it is fast.
        globe::Vector spin;
        double size = 0.0;
    };
    /// Old land that never sinks. A continent is a few of them grown together.
    struct Shield {
        globe::Vector middle;
        double radius = 0.0;
    };

    void place_plates();
    void place_shields();
    void place_hot_spots();
    [[nodiscard]] double crust(const globe::Vector& direction, const globe::Vector& bent) const;
    /// The plate that a place lies on, and how far off it is.
    struct Nearest {
        std::size_t plate = 0;
        double distance = 99.0;
    };
    [[nodiscard]] Nearest nearest(const globe::Vector& direction) const;

    const Dice& dice_;
    std::vector<Plate> plates_;
    std::vector<Shield> shields_;
    std::vector<HotSpot> hot_spots_;
};

}  // namespace vw::planet_maker
