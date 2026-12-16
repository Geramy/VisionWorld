#pragma once

#include <VWLoomRender/Scene/LoomSceneTypes.hpp>
#include <VWPhysics/Backends/Loom/MetalRtAccel.hpp>
#include <VWPhysics/Shapes/MeshBvh.hpp>

#include <span>

namespace vw::loom_render {

struct NativeMetalRtResult {
    double primary_shade_ms = 0.0;
    double primary_plus_rt_shadow_ms = 0.0;
    bool ok = false;
};

#ifdef __APPLE__
/// Benchmarks Apple's native Metal RT shader (`metal::raytracing::intersector<triangle_data, instancing>`)
/// on the exact same scene (triangles, BLAS slices, TLAS instances, terrain, and camera) as Loom.
[[nodiscard]] NativeMetalRtResult benchmark_native_metal_rt(
    std::span<const physics::MeshTriangle> tris,
    std::span<const physics::RtBlasSlice> blas_slices,
    std::span<const physics::RtInstanceDesc> rt_instances,
    std::span<const LoomInstance> instances,
    std::span<const TriColor> colors,
    std::span<const float> terrain,
    const RenderCamera& cam,
    int iters);
#endif

}  // namespace vw::loom_render
