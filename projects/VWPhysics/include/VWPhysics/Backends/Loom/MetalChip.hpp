#pragma once

#include <VWPhysics/Backends/Loom/IChip.hpp>
#include <VWPhysics/Backends/Loom/MetalRtAccel.hpp>
#include <VWPhysics/Stages/IBackEnd.hpp>

#include <memory>
#include <string>

namespace vw::physics {

/// The graphics chip of an Apple device, from the M5 on. It shares its memory with the
/// processor. Elsewhere, and on older chips, it is never ready.
class MetalChip : public IChip<MetalChip> {
public:
    static constexpr BackEndId kId = BackEndId::LoomApple10;

    /// Kernels are NAME.apple10.metallib in `folder`, as tools/physics/kernels.py wrote them.
    explicit MetalChip(std::string folder);
    ~MetalChip();
    MetalChip(const MetalChip&) = delete;
    MetalChip& operator=(const MetalChip&) = delete;

    /// Zero-copy native Metal handles (`id<MTLBuffer>`, `id<MTLSharedEvent>`) for direct GPU handoff.
    [[nodiscard]] void* native_buffer(const ChipMemory& memory) const;
    [[nodiscard]] void* done_event() const;
    [[nodiscard]] std::uint64_t done_value() const;
    [[nodiscard]] bool wait_value(std::uint64_t value) const;
    /// Optional Apple Silicon hardware raytracing acceleration structure bridge.
    [[nodiscard]] bool has_hardware_rt() const;
    [[nodiscard]] bool sync_rt_blas(std::span<const MeshTriangle> tris,
                                    std::span<const RtBlasSlice> slices);
    [[nodiscard]] ChipMemory sync_rt_tlas(std::span<const RtInstanceDesc> instances);

private:
    friend class IChip<MetalChip>;

    [[nodiscard]] bool do_is_ready() const;
    [[nodiscard]] ChipMemory do_take(std::size_t bytes, MemoryUse use);
    void do_give_back(const ChipMemory& memory);
    [[nodiscard]] KernelId do_load(std::string_view name);
    void do_launch(KernelId kernel, std::span<const ChipMemory> memory, const Workgroups& groups,
                   Order order);
    void do_send();
    [[nodiscard]] bool do_finish();
    [[nodiscard]] bool do_is_idle() const;
    [[nodiscard]] double do_milliseconds() const;

    struct Inside;
    std::unique_ptr<Inside> inside_;
};

}  // namespace vw::physics
