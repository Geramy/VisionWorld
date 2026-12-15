#include <VWPhysics/Contacts/AsShape.hpp>
#include <VWPhysics/Contacts/MeshTouch.hpp>
#include <VWPhysics/Contacts/PolytopeTouch.hpp>
#include <VWPhysics/Contacts/ShapeTouch.hpp>

#include <type_traits>

namespace vw::physics {

bool ShapeTouch::find(const Shape& a, const Turn& turn_a, const Shape& b, const Turn& turn_b,
                      Hulls hulls, float margin, Manifold& manifold, Meshes meshes) {
    if (a.sort == ShapeSort::Mesh || b.sort == ShapeSort::Mesh) {
        return MeshTouch::find(a, turn_a, b, turn_b, hulls, meshes, margin, manifold);
    }
    return as_shape(a, hulls, {}, turn_a, [&]<typename A>(const A& first) {
        return as_shape(b, hulls, manifold.offset, turn_b, [&]<typename B>(const B& second) {
            constexpr bool kIsRoundA = std::is_same_v<A, Round>;
            constexpr bool kIsRoundB = std::is_same_v<B, Round>;
            if constexpr (kIsRoundA && kIsRoundB) {
                return RoundTouch::find(first, second, margin, manifold);
            } else if constexpr (kIsRoundB) {
                return RoundTouch::find(first, second, margin, manifold);
            } else if constexpr (kIsRoundA) {
                const bool touches = RoundTouch::find(second, first, margin, manifold);
                manifold.normal = -manifold.normal;
                return touches;
            } else {
                return PolytopeTouch<A, B>{first, second, margin}.find(manifold);
            }
        });
    });
}

}  // namespace vw::physics
