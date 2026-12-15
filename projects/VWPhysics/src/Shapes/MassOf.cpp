#include <VWPhysics/Shapes/MassOf.hpp>

namespace vw::physics {
namespace {

[[nodiscard]] Real3 inertia_of(const Shape& shape, float kilograms) {
    if (shape.sort == ShapeSort::Box || shape.sort == ShapeSort::Mesh) {
        const auto third = kilograms / 3.0F;
        const auto x = shape.half.x * shape.half.x;
        const auto y = shape.half.y * shape.half.y;
        const auto z = shape.half.z * shape.half.z;
        return Real3{y + z, x + z, x + y} * third;
    }
    // A cylinder of length 2h between two half balls.
    const auto r = shape.radius;
    const auto h = shape.half.y;
    const auto tube = 2.0F * h / (2.0F * h + 4.0F / 3.0F * r) * kilograms;
    const auto ends = kilograms - tube;
    const auto along = tube * r * r * 0.5F + ends * 0.4F * r * r;
    const auto across = tube * (r * r * 0.25F + h * h / 3.0F) +
                        ends * (0.4F * r * r + h * h + 0.75F * h * r);
    return {across, along, across};
}

}  // namespace

MassOf MassOf::shape(const Shape& shape, Hulls hulls, float density, float kilograms) {
    const auto weight = kilograms > 0.0F ? kilograms : shape.cubic_metres * density;
    if (shape.sort == ShapeSort::Hull) {
        const auto& hull = hulls[shape.hull];
        const auto squared = shape.radius * shape.radius;
        return {weight, hull.inertia * (squared * weight)};
    }
    return {weight, inertia_of(shape, weight)};
}

}  // namespace vw::physics
