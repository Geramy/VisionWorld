#pragma once

#include <VWNature/Shape/Drainage.hpp>
#include <VWNature/Shape/Relief.hpp>
#include <VWNature/Shape/Rivers.hpp>

#include <cstdint>
#include <vector>

namespace vw::nature {

/// Draws rivers as winding lines through the cells that carry much water.
class RiverCourse {
public:
    /// Cells that `is_dry` marks show no river, however much water comes.
    RiverCourse(const Relief& relief, const Drainage& drainage, std::vector<std::uint8_t> is_dry = {});

    [[nodiscard]] std::vector<Rivers::Reach> draw() const;

private:
    struct Point {
        float x = 0.0F;
        float z = 0.0F;
        float level = 0.0F;
        float half_width = 0.0F;
    };

    [[nodiscard]] static Point between(const Point& a, const Point& b, float share);
    [[nodiscard]] bool is_river(std::uint32_t cell) const;
    [[nodiscard]] Point at(std::uint32_t cell) const;
    /// The river that brings a cell the most water, or the cell itself at a spring.
    [[nodiscard]] std::vector<std::uint32_t> largest_above() const;

    const Relief& relief_;
    const Drainage& drainage_;
    std::vector<std::uint8_t> is_dry_;
};

}  // namespace vw::nature
