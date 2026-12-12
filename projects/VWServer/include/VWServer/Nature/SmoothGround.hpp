#pragma once

#include <VWServer/Nature/Relief.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::server {

/// The worn ground of an area between its cells, without any edge or corner.
class SmoothGround {
public:
    struct Point {
        /// Metres above the sea.
        double height = 0.0;
        /// Metres up for each metre across.
        double rise_x = 0.0;
        double rise_z = 0.0;
    };

    explicit SmoothGround(const Relief& relief);

    /// Deep sea outside the land of the area.
    [[nodiscard]] Point at(double x, double z) const;

    [[nodiscard]] std::size_t bytes() const { return heights_.size() * sizeof(std::int16_t); }

private:
    /// Finer than anyone can see, up to one kilometre.
    static constexpr double kStepsPerMetre = 32.0;

    double cell_metres_;
    /// Only the part that is not deep sea.
    double corner_x_ = 0.0;
    double corner_z_ = 0.0;
    std::size_t columns_ = 0;
    std::size_t rows_ = 0;
    std::vector<std::int16_t> heights_;
};

}  // namespace vw::server
