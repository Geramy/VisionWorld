#pragma once

#include <array>
#include <cstdint>

namespace vw::loom_render {

/// Render mode bitflags carried in `RenderCamera::render_flags`.
inline constexpr std::int32_t kRenderFlagCompactBvh = 1 << 1;
inline constexpr std::int32_t kRenderFlagTileBinning = 1 << 2;

/// Screen-space tile binning constants (`32x32` screen tiles, 16 max instances/tile + global list).
inline constexpr std::int32_t kBinTileShift = 5;
inline constexpr std::int32_t kBinTileSize = 32;
inline constexpr std::int32_t kMaxTileRefs = 16;

/// Camera + scene + heightfield + binning + quantized-BVH descriptor (256 B, buffer 0).
struct alignas(16) RenderCamera {
    std::int32_t width = 0;
    std::int32_t height = 0;
    std::int32_t tlas_count = 0;
    std::int32_t terrain_side = 0;          // 0 = flat helipad, >0 = N x N heightfield grid
    std::array<float, 4> pos{};             // xyz, tan(fov_y * 0.5)
    std::array<float, 4> right{};           // xyz, aspect
    std::array<float, 4> up{};              // xyz, sea_level
    std::array<float, 4> fwd{};             // xyz, sun_strength
    std::array<float, 4> sun{};             // normalized xyz toward sun, time_sec
    std::array<float, 4> terrain_origin{};  // origin_x, origin_z, cell_size, inv_cell_size
    std::array<float, 4> sky_horizon{};     // rgb, fog_distance
    std::array<float, 4> sky_zenith{};      // rgb, 0
    std::array<float, 4> terrain_bounds{};  // min_y, max_y, cloud_coverage (0..1), 0
    std::int32_t shadow_tlas_offset = 0;    // offset in tlas/qtlas buffer for shadow-caster TLAS
    std::int32_t shadow_tlas_count = 0;     // node count of shadow-caster TLAS
    std::int32_t inst_count = 0;            // number of active instances in inst/inst_aabb buffers
    std::int32_t render_flags = kRenderFlagTileBinning;
    std::int32_t pixel_offset = 0;          // pixel offset into pixels buffer (0 for eye 0, w*h for eye 1)
    std::int32_t tiles_x = 0;               // ceil(width / 32)
    std::int32_t tiles_y = 0;               // ceil(height / 32)
    std::int32_t quant_ready = 0;           // 1 when 16-byte quantized BVH buffer is valid
    std::array<float, 4> q_origin{};        // primary quantized BVH root lo.xyz, 0
    std::array<float, 4> q_scale{};         // primary quantized BVH (hi - lo) / 65535, 0
    std::array<float, 4> q_sh_origin{};     // shadow quantized BVH root lo.xyz, 0
    std::array<float, 4> q_sh_scale{};      // shadow quantized BVH (hi - lo) / 65535, 0
};
static_assert(sizeof(RenderCamera) == 256);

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

}  // namespace vw::loom_render
