#pragma once

#include <VWServer/Nature/AreaLibrary.hpp>
#include <VWServer/Nature/LandArea.hpp>
#include <VWServer/Nature/LandAreas.hpp>

#include <array>
#include <cstddef>
#include <memory>
#include <vector>

namespace vw::server {

/// A square piece of the world and the areas it lies in, most often a single one. All
/// places are metres from the start.
class LandSquare {
public:
    LandSquare(double x, double z, double side) : x_(x), z_(z), side_(side) {}

    /// True when take_areas() will not have to wait. Otherwise asks for the areas.
    [[nodiscard]] bool is_ready(AreaLibrary& library, AreaLibrary::Need need) const;

    void take_areas(AreaLibrary& library);

    /// Metres above the sea. Only after take_areas().
    [[nodiscard]] double height(double x, double z);

private:
    /// Corners of patches along a side. What such a grid misses is deep sea, which is the
    /// same in the area next to it.
    static constexpr std::size_t kLooks = 33;
    /// So few at first, as most squares are asked for again and again until they are ready.
    static constexpr std::size_t kFirstLooks = 5;

    /// The area of each corner, row after row. Only one when there is no other.
    [[nodiscard]] std::vector<LandAreaId> look(const LandAreas& areas, std::size_t looks) const;

    double x_;
    double z_;
    double side_;
    /// For each corner that was looked at.
    std::vector<std::shared_ptr<const LandArea>> areas_;
    FineGround::Memory memory_;
};

}  // namespace vw::server
