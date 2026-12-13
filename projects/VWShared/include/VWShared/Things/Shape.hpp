#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace vw::things {

/// What a thing looks and feels like. Each fills the box of its size, with its middle in the
/// middle of the box. Values are stored: never reuse or renumber one.
enum class Shape : std::uint8_t {
    Box = 1,
    /// Its three sides are equal.
    Ball = 2,
    /// Upright, and round: x and z are equal.
    Cylinder = 3,
    /// Upright with the tip on top, and round: x and z are equal.
    Cone = 4,
    /// A box cut from its lowest edge at -z to its highest edge at +z.
    Ramp = 5,
};

struct ShapeFacts {
    Shape shape{};
    std::string_view name;
    /// Of the finest picture of it. This is what counts against the limit of a piece of land.
    std::uint32_t triangles = 0;
    /// How much of its box it fills, for its weight.
    float filled = 1.0F;
};

inline constexpr std::array kShapes{
    ShapeFacts{Shape::Box, "box", 12, 1.0F},
    ShapeFacts{Shape::Ball, "ball", 960, 0.523'599F},
    ShapeFacts{Shape::Cylinder, "cylinder", 128, 0.785'398F},
    ShapeFacts{Shape::Cone, "cone", 64, 0.261'799F},
    ShapeFacts{Shape::Ramp, "ramp", 8, 0.5F},
};

/// Null for a number that is no shape.
[[nodiscard]] constexpr const ShapeFacts* facts_of(Shape shape) {
    for (const auto& facts : kShapes) {
        if (facts.shape == shape) {
            return &facts;
        }
    }
    return nullptr;
}

}  // namespace vw::things
