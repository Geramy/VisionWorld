#pragma once

#include <VWServer/Nature/Drainage.hpp>
#include <VWServer/Nature/Relief.hpp>
#include <VWServer/Nature/Rivers.hpp>

#include <cstdint>
#include <vector>

namespace vw::server {

/// Draws rivers as winding lines through the cells that carry much water.
class RiverCourse {
public:
    RiverCourse(const Relief& relief, const Drainage& drainage);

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
};

}  // namespace vw::server
