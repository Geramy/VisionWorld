#pragma once

#include <VWPhysics/Backends/Loom/IChip.hpp>
#include <VWPhysics/Shapes/MeshBvh.hpp>

#include <array>
#include <cstdint>
#include <memory>
#include <span>

namespace vw::physics {

/// Contiguous slice of triangles inside the shared triangle pool belonging to one BLAS.
struct RtBlasSlice {
    std::int32_t tri_offset = 0;
    std::int32_t tri_count = 0;
};

/// One placed TLAS instance transform (4 column vectors of 3 floats = `MTLPackedFloat4x3`).
struct RtInstanceDesc {
    std::array<float, 12> columns{};
    std::uint32_t blas_index = 0;
    std::uint32_t mask = 0xFFU;
};

/// Manages Apple Silicon `MTLAccelerationStructure` BLASes and TLAS for Loom hardware RT.
class MetalRtAccel {
public:
    MetalRtAccel(void* device, void* queue, void* residency_set);
    ~MetalRtAccel();
    MetalRtAccel(const MetalRtAccel&) = delete;
    MetalRtAccel& operator=(const MetalRtAccel&) = delete;

    [[nodiscard]] bool is_supported() const;
    [[nodiscard]] bool has_tlas() const;
    [[nodiscard]] void* tlas_object() const;
    [[nodiscard]] bool sync_blas(std::span<const MeshTriangle> tris,
                                 std::span<const RtBlasSlice> slices,
                                 bool& residency_dirty);
    [[nodiscard]] ChipMemory sync_tlas(std::span<const RtInstanceDesc> instances,
                                       bool& residency_dirty);
    void encode_resources(void* compute_encoder) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace vw::physics
