#pragma once

#include <VWShared/Things/Material.hpp>
#include <VWShared/Things/Shape.hpp>
#include <VWShared/Things/ThingSize.hpp>

#include <cstdint>

namespace vw::things {

/// What a thing is, wherever it stands.
struct ThingForm {
    static constexpr std::uint32_t kWhite = 0xFF'FF'FF;

    /// A known shape and material, with a size that the shape can have.
    [[nodiscard]] bool is_valid() const;

    /// The form must be valid.
    [[nodiscard]] std::uint32_t triangles() const { return facts_of(shape)->triangles; }
    [[nodiscard]] float kilograms() const;
    /// From its middle to the corner that is furthest away.
    [[nodiscard]] float reach_metres() const;

    [[nodiscard]] bool operator==(const ThingForm&) const = default;

    Shape shape = Shape::Box;
    Material material = Material::Stone;
    /// Red, green and blue, 8 bits each, with red the highest. White shows the material as
    /// it is.
    std::uint32_t color = kWhite;
    ThingSize size{};
};

/// The size that comes nearest to `wanted` and that `shape` can have.
[[nodiscard]] ThingSize fitted(Shape shape, const ThingSize& wanted);

}  // namespace vw::things
