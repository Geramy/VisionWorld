#pragma once

#include <VWPhysics/Backends/Loom/IChip.hpp>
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
