#pragma once

#include <VWPhysics/Registry/BodyKind.hpp>
#include <VWPhysics/Registry/Material.hpp>
#include <VWPhysics/Registry/Refusal.hpp>
#include <VWPhysics/Shapes/Shape.hpp>

#include <cstddef>
#include <optional>
#include <vector>

namespace vw::physics {

/// Everything that is described by numbers instead of code. Filled once, before the world is
/// made from it. add() says why it refuses something; the world then goes without it.
class Catalogue {
public:
    [[nodiscard]] Refusal add(MaterialId id, const Material& material);
    [[nodiscard]] Refusal add(ShapeId id, const Shape& shape);
    /// Its shape and material have to be there already.
    [[nodiscard]] Refusal add(KindId id, const BodyKind& kind);

    [[nodiscard]] const Material* find(MaterialId id) const;
    [[nodiscard]] const Shape* find(ShapeId id) const;
    [[nodiscard]] const BodyKind* find(KindId id) const;

    /// By their numbers. Numbers that nobody gave have the usual one.
    [[nodiscard]] std::vector<Material> all_materials() const;

    /// Whether something can be made so, with numbers that are all registered.
    [[nodiscard]] Refusal check(const BodyKind& kind) const;
    /// The shape of something that passed check(), in its size.
    [[nodiscard]] Shape shape_of(const BodyKind& kind) const;

private:
    template <typename T>
    using Shelf = std::vector<std::optional<T>>;

    Shelf<Material> materials_;
    Shelf<Shape> shapes_;
    Shelf<BodyKind> kinds_;
};

}  // namespace vw::physics
