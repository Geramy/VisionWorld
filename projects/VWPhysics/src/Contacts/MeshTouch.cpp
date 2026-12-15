#include <VWPhysics/Contacts/MeshTouch.hpp>

#include <VWPhysics/Contacts/MeshKernelMath.hpp>
#include <VWPhysics/Contacts/MeshTouchMath.hpp>

namespace vw::physics {

bool MeshTouch::find(const Shape& a, const Turn& turn_a, const Shape& b, const Turn& turn_b,
                     Hulls hulls, Meshes meshes, float margin, Manifold& manifold) {
    if (meshes.empty()) {
        return false;
    }
    if (a.sort == ShapeSort::Mesh) {
        if (a.hull >= meshes.headers.size()) {
            return false;
        }
        return mesh_touch_other(a, turn_a, b, turn_b, hulls, meshes.headers.data(),
                                meshes.nodes.data(), meshes.triangles.data(),
                                static_cast<std::uint32_t>(meshes.headers.size()), margin,
                                manifold);
    }
    if (b.sort == ShapeSort::Mesh) {
        if (b.hull >= meshes.headers.size()) {
            return false;
        }
        Manifold swapped;
        swapped.offset = -manifold.offset;
        if (!mesh_touch_other(b, turn_b, a, turn_a, hulls, meshes.headers.data(),
                              meshes.nodes.data(), meshes.triangles.data(),
                              static_cast<std::uint32_t>(meshes.headers.size()), margin, swapped)) {
            return false;
        }
        manifold.normal = -swapped.normal;
        manifold.count = swapped.count;
        for (std::uint32_t i = 0; i < swapped.count; ++i) {
            manifold.points[i] = swapped.points[i];
            manifold.points[i].arm = swapped.points[i].arm + manifold.offset;
        }
        return true;
    }
    return false;
}

}  // namespace vw::physics
