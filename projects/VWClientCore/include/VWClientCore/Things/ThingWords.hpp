#pragma once

#include <VWShared/Things/Shape.hpp>

#include <array>
#include <string_view>

namespace vw::client {

/// What a shape is called in English, and the name of an SF Symbol for it.
struct ShapeWords {
    things::Shape shape{};
    std::string_view name;
    std::string_view symbol;
};

/// In the order in which they are offered.
inline constexpr std::array kShapeWords{
    ShapeWords{things::Shape::Box, "Box", "cube"},
    ShapeWords{things::Shape::Ball, "Ball", "circle"},
    ShapeWords{things::Shape::Cylinder, "Cylinder", "cylinder"},
    ShapeWords{things::Shape::Cone, "Cone", "cone"},
    ShapeWords{things::Shape::Ramp, "Ramp", "righttriangle"}};
static_assert(kShapeWords.size() == things::kShapes.size());

[[nodiscard]] constexpr std::string_view name_of(things::Shape shape) {
    for (const auto& words : kShapeWords) {
        if (words.shape == shape) {
            return words.name;
        }
    }
    return {};
}

}  // namespace vw::client
