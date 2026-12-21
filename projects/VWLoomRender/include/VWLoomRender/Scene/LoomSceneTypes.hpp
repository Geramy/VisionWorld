#pragma once

#include <VWPhysics/Backends/Loom/MetalRtAccel.hpp>

#include <algorithm>
#include <array>
#include <cstdint>

namespace vw::loom_render {

/// Render mode bitflags carried in `RenderCamera::render_flags`.
inline constexpr std::int32_t kRenderFlagCompactBvh = 1 << 1;
inline constexpr std::int32_t kRenderFlagTileBinning = 1 << 2;
inline constexpr std::int32_t kRenderFlagShadowMap = 1 << 3;
inline constexpr std::int32_t kRenderFlagHardwareRt = 1 << 4;
inline constexpr std::int32_t kRenderFlagFoveated = 1 << 5;
/// Byte offset after `RenderCamera` (368 B) where optional 1D foveation LUT (`ndcx[w]`, `ndcy[h]`) starts.
inline constexpr std::size_t kFoveaLutByteOffset = 384U;

/// Screen-space tile binning constants (`16x16` screen tiles, 32 depth-sorted instances/tile + global list).
inline constexpr std::int32_t kBinTileShift = 4;
inline constexpr std::int32_t kBinTileSize = 16;
inline constexpr std::int32_t kMaxTileRefs = 32;

/// Pure-Loom directional compute shadow map parameters (matches Metal `ShadowMapPass`).
inline constexpr std::int32_t kShadowMapSize = 2048;
inline constexpr float kShadowHalfExtent = 72.0F;
inline constexpr float kShadowHalfDepth = 120.0F;

/// Pure-Loom cached 2-layer periodic world cloud map (`RGBA8`: R=low, G=sun_shade, B=high cirrus).
inline constexpr std::int32_t kCloudMapSize = 1024;
inline constexpr float kCloudPeriodMetres = 65536.0F;

/// Camera + scene + heightfield + shadow-map + cloud + ground-texture descriptor (368 B, buffer 0).
struct alignas(16) RenderCamera {
    std::int32_t width = 0;
    std::int32_t height = 0;
    std::int32_t tlas_count = 0;
    std::int32_t terrain_side = 0;          // 0 = flat helipad, >0 = N x N heightfield grid
    std::array<float, 4> pos{};             // xyz, tan(fov_y * 0.5)
    std::array<float, 4> right{};           // xyz, aspect
    std::array<float, 4> up{};              // xyz, sea_level
    std::array<float, 4> fwd{};             // xyz, inv_width (stamped by renderer)
    std::array<float, 4> sun{};             // normalized xyz toward sun, time_sec
    std::array<float, 4> terrain_origin{};  // origin_x, origin_z, cell_size, inv_cell_size
    std::array<float, 4> sky_horizon{};     // rgb, fog_distance
    std::array<float, 4> sky_zenith{};      // rgb, inv_fog_distance (stamped by renderer)
    std::array<float, 4> terrain_bounds{};  // min_y, max_y, cloud_coverage (0..1), inv_height (stamped)
    std::int32_t shadow_tlas_offset = 0;    // offset in tlas/qtlas buffer for shadow-caster TLAS
    std::int32_t shadow_tlas_count = 0;     // node count of shadow-caster TLAS
    std::int32_t inst_count = 0;            // number of active instances in inst/inst_aabb buffers
    std::int32_t render_flags = kRenderFlagTileBinning | kRenderFlagShadowMap;
    std::int32_t pixel_offset = 0;          // pixel offset into pixels buffer (0 for eye 0, w*h for eye 1)
    std::int32_t tiles_x = 0;               // ceil(width / 16)
    std::int32_t tiles_y = 0;               // ceil(height / 16)
    std::int32_t quant_ready = 0;           // 1 when 16-byte quantized BVH buffer is valid
    std::array<float, 4> q_origin{};        // primary quantized BVH root lo.xyz, 0
    std::array<float, 4> q_scale{};         // primary quantized BVH (hi - lo) / 65535, 0
    std::array<float, 4> q_sh_origin{};     // shadow quantized BVH root lo.xyz, 0
    std::array<float, 4> q_sh_scale{};      // shadow quantized BVH (hi - lo) / 65535, 0
    std::array<float, 4> sh_right{};        // shadow ortho right.xyz / half_ext, -cx / half_ext
    std::array<float, 4> sh_up{};           // shadow ortho up.xyz / half_ext, -cy / half_ext
    std::array<float, 4> sh_fwd{};          // shadow ortho fwd.xyz / (2*half_depth), (half_depth - cz) / (2*half_depth)
    std::int32_t shadow_side = 0;           // 2048 when compute shadow map is active, 0 for RT shadow fallback
    std::uint32_t cloud_seed = 0;           // shared world weather seed (`VWClouds::seed`)
    std::int32_t cloud_side = 0;            // 1024 when cached 2-layer cloud map is valid, 0 otherwise
    std::int32_t ground_tex_size = 0;       // 1024 when mipmapped `ground-detail` RGBA8 atlas is loaded, 0 otherwise
    std::array<float, 4> cloud_pattern{};   // low.x, low.y, high.x, high.y (metres, from `VWClouds::pattern`)
    std::array<float, 4> cloud_params{};    // cover (0..1), change, 1/65536, 0
    std::array<float, 4> ground_params{};   // ground_offset.x, ground_offset.y, ground_blur, 0
};
static_assert(sizeof(RenderCamera) == 368);

/// Parameters for `LoomBakeClouds` (48 B, buffer 0).
struct alignas(16) CloudBakeParams {
    std::int32_t side = kCloudMapSize;
    std::uint32_t seed = 0;
    float cover = 0.0F;
    float change = 0.0F;
    std::array<float, 4> sun_dir{};         // normalized sun xyz, 0
    std::array<float, 4> pad{};
};
static_assert(sizeof(CloudBakeParams) == 48);

/// Orthographic sun camera for `LoomShadowDepth` (96 B, buffer 0).
struct alignas(16) ShadowCamera {
    std::int32_t side = 0;
    std::int32_t sh_tlas_offset = 0;
    std::int32_t sh_tlas_count = 0;
    std::int32_t pad0 = 0;
    std::array<float, 4> origin{};  // near sun-plane center xyz, 2 * kShadowHalfDepth
    std::array<float, 4> right{};   // right_unit * kShadowHalfExtent, 0
    std::array<float, 4> up{};      // up_unit * kShadowHalfExtent, 0
    std::array<float, 4> fwd{};     // -sun_dir (unit), 1 / (2 * kShadowHalfDepth)
    std::array<float, 4> pad1{};
};
static_assert(sizeof(ShadowCamera) == 96);

/// World-space AABB + flags for screen-space tile binning and aligned-box fast-path (32 B, buffer 8).
struct alignas(16) InstanceAabb {
    std::array<float, 4> lo_flags{};  // wlo.xyz, bitcast<float>(flags)
    std::array<float, 4> hi_id{};     // whi.xyz, bitcast<float>(inst_idx)
};
static_assert(sizeof(InstanceAabb) == 32);

/// Compact 16-byte quantized stackless BVH node (single 128-bit GPU load, buffer 11).
/// `miss_leaf`: bits 16..31 = miss_next u16 (65535 = -1), bit 15 = is_leaf,
/// bit 14 = is_aligned_box, bits 0..13 = inst_idx (for 1-instance leaves, up to 16383).
struct alignas(16) QuantizedNode {
    std::uint32_t qlo_xy = 0;       // u16(lo.x) | (u16(lo.y) << 16)
    std::uint32_t qlo_z_qhi_x = 0;  // u16(lo.z) | (u16(hi.x) << 16)
    std::uint32_t qhi_yz = 0;       // u16(hi.y) | (u16(hi.z) << 16)
    std::uint32_t miss_leaf = 0;    // (miss_u16 << 16) | (is_leaf << 15) | (aligned << 14) | inst_idx
};
static_assert(sizeof(QuantizedNode) == 16);

/// Pre-order stackless (threaded) SAH BVH node (32 B, used for both TLAS and BLAS).
/// Internal node: `leaf_packed == 0` -> hit enters `cur + 1`, miss jumps to `miss_next`.
/// Leaf node: `leaf_packed != 0` -> `count = leaf_packed & 0xFF`, `first = leaf_packed >> 8`;
/// after testing `[first, first + count)`, jumps to `miss_next` (`-1` terminates).
struct alignas(16) ThreadedNode {
    std::array<float, 4> lo_miss{};  // lo.xyz, bitcast<float>(miss_next)
    std::array<float, 4> hi_leaf{};  // hi.xyz, bitcast<float>(leaf_packed)
};
static_assert(sizeof(ThreadedNode) == 32);

/// One placed/dynamic scene object referenced by TLAS leaves (128 B = 8 x float4, buffer 2).
/// Stores world->local inverse affine rows (rotation^T * inv_scale) + local-space BLAS offset.
struct alignas(16) LoomInstance {
    std::array<float, 4> inv_row0{};  // world->local row 0 (xyz, tx)
    std::array<float, 4> inv_row1{};  // world->local row 1 (xyz, ty)
    std::array<float, 4> inv_row2{};  // world->local row 2 (xyz, tz)
    std::array<float, 4> rot_row0{};  // local->world normal row 0 (xyz, 0)
    std::array<float, 4> rot_row1{};  // local->world normal row 1 (xyz, 0)
    std::array<float, 4> rot_row2{};  // local->world normal row 2 (xyz, 0)
    std::int32_t blas_node_offset = 0;
    std::int32_t blas_node_count = 0;
    std::int32_t reserved = 0;
    std::uint32_t flags = 0;          // bit 0: override_color, bit 1: smooth ball, bit 2: smooth cyl, bit 3: smooth cone
    std::array<float, 4> override_color{};  // rgba (rgb + gloss) when flags & 1
};
static_assert(sizeof(LoomInstance) == 128);

/// Per-triangle linear RGB base color + specular gloss (16 B, LoomWorldTrace buffer 5).
struct alignas(16) TriColor {
    float r = 0.7F;
    float g = 0.7F;
    float b = 0.7F;
    float gloss = 0.25F;
};
static_assert(sizeof(TriColor) == 16);

/// Per-triangle UV interpolation, model texture descriptor, and packed octahedral smooth vertex normals
/// (48 B, LoomEdgeResolve buffer 14). `tex_side == 0` disables texture lookup; `smooth_flags == 0` uses flat normal.
struct alignas(16) TriUv {
    float u0 = 0.0F;
    float v0 = 0.0F;
    float du1 = 0.0F;
    float dv1 = 0.0F;
    float du2 = 0.0F;
    float dv2 = 0.0F;
    std::int32_t tex_offset = 0;
    std::int32_t tex_side = 0;
    std::uint32_t n0_oct = 0U;
    std::uint32_t n1_oct = 0U;
    std::uint32_t n2_oct = 0U;
    std::uint32_t smooth_flags = 0U;
};
static_assert(sizeof(TriUv) == 48);

/// Local-space bounds of one uploaded BLAS mesh.
struct BlasHandle {
    std::int32_t node_offset = 0;
    std::int32_t node_count = 0;
    std::int32_t tri_offset = 0;
    std::int32_t tri_count = 0;
    std::array<float, 3> lo{};
    std::array<float, 3> hi{};
    [[nodiscard]] bool valid() const { return node_count > 0; }
};

/// World-space transform for an object instance placed into a Loom frame.
struct InstanceSpec {
    BlasHandle blas{};
    std::array<float, 3> position{};
    std::array<float, 4> rotation{0.0F, 0.0F, 0.0F, 1.0F};  // unit quaternion (x,y,z,w)
    std::array<float, 3> scale{1.0F, 1.0F, 1.0F};
    TriColor override_color{};
    bool use_override_color = false;
    std::uint32_t shape_flags = 0;  // optional LoomPrimitives::kFlagSmooth* bits
};

/// Packs an `InstanceSpec` world transform into `MTLPackedFloat4x3` (4 columns x 3 floats).
inline physics::RtInstanceDesc pack_rt_instance(const InstanceSpec& sp, std::uint32_t blas_idx, std::uint32_t mask) {
    const float qx = sp.rotation[0], qy = sp.rotation[1], qz = sp.rotation[2], qw = sp.rotation[3];
    const float r00 = 1.0F - 2.0F * (qy * qy + qz * qz), r01 = 2.0F * (qx * qy - qw * qz), r02 = 2.0F * (qx * qz + qw * qy);
    const float r10 = 2.0F * (qx * qy + qw * qz), r11 = 1.0F - 2.0F * (qx * qx + qz * qz), r12 = 2.0F * (qy * qz - qw * qx);
    const float r20 = 2.0F * (qx * qz - qw * qy), r21 = 2.0F * (qy * qz + qw * qx), r22 = 1.0F - 2.0F * (qx * qx + qy * qy);
    const float sx = std::max(1.0e-4F, sp.scale[0]), sy = std::max(1.0e-4F, sp.scale[1]), sz = std::max(1.0e-4F, sp.scale[2]);
    return {{r00 * sx, r10 * sx, r20 * sx, r01 * sy, r11 * sy, r21 * sy,
             r02 * sz, r12 * sz, r22 * sz, sp.position[0], sp.position[1], sp.position[2]}, blas_idx, mask};
}

}  // namespace vw::loom_render
