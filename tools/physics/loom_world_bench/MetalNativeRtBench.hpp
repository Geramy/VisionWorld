#pragma once

#include <VWLoomRender/Scene/LoomSceneTypes.hpp>
#include <VWPhysics/Backends/Loom/MetalRtAccel.hpp>
#include <VWPhysics/Shapes/MeshBvh.hpp>

#include <cstdint>
#include <span>

namespace vw::loom_render {

struct NativeMetalRtResult {
    double primary_shade_ms = 0.0;
    double primary_plus_rt_shadow_ms = 0.0;
    bool ok = false;
};

#ifdef __APPLE__
/// Benchmarks Apple's native Metal RT shader (`metal::raytracing::intersector<triangle_data, instancing>`)
/// with full visual parity to Loom HW-RT (2-layer clouds + cloud shadows, ground biome + noise detail,
/// Atmosphere sky/daylight/haze, Fresnel ocean, smooth ball/cyl/cone normals, `kLooks[]` Fresnel/glint,
/// model UV textures, and live HW-RT `any_hit` shadows) on the exact same scene as Loom.
[[nodiscard]] NativeMetalRtResult benchmark_native_metal_rt(
    std::span<const physics::MeshTriangle> tris,
    std::span<const physics::RtBlasSlice> blas_slices,
    std::span<const physics::RtInstanceDesc> rt_instances,
    std::span<const LoomInstance> instances,
    std::span<const TriColor> colors,
    std::span<const float> terrain,
    const RenderCamera& cam,
    int iters,
    std::span<const TriUv> tri_uvs = {},
    std::span<const std::uint32_t> model_atlas = {});
#endif

}  // namespace vw::loom_render
