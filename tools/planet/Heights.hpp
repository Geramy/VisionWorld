#pragma once

#include "Plates.hpp"
#include "World.hpp"

#include <vector>

namespace vw::planet_maker {

/// Makes land and sea from the plates, and looks after how high the land is.
class Heights {
public:
    /// `land` is which share of the planet is land, from 0 to 1.
    Heights(World& world, double land);

    /// What rises at each cell, before water takes some of it.
    [[nodiscard]] std::vector<float> rise() const;
    /// Brings the highest thousandth of the land to 3600 m, whatever the size of a cell.
    void settle();
    /// Digs hollows where lakes can be.
    void make_hollows();

private:
    [[nodiscard]] double land_height(const globe::Vector& here, const Plates::Lie& lie, double inland) const;
    [[nodiscard]] double sea_height(const globe::Vector& here, const Plates::Lie& lie, double inland) const;
    [[nodiscard]] double hot_spot_height(const globe::Vector& here) const;

    World& world_;
    Plates plates_;
    std::vector<Plates::Lie> lies_;
};

}  // namespace vw::planet_maker
