#pragma once

#include <VWPhysics/Backends/Loom/AmdDriver.hpp>
#include <VWPhysics/Backends/Loom/IChip.hpp>
#include <VWPhysics/Stages/IBackEnd.hpp>

#include <string>
#include <utility>

namespace vw::physics {

/// The Ryzen AI Max+ 395 shares its memory with the processor, the Radeon AI PRO R9700 has
/// its own.
template <BackEndId Id>
    requires(Id == BackEndId::LoomGfx1151 || Id == BackEndId::LoomGfx1201)
class AmdChip : public IChip<AmdChip<Id>> {
public:
    static constexpr BackEndId kId = Id;

    /// Kernels are NAME.CHIP.hsaco in `folder`, as the Loom compiler wrote them.
    explicit AmdChip(std::string folder)
        : driver_(std::move(folder), Id == BackEndId::LoomGfx1151 ? "gfx1151" : "gfx1201") {}

private:
    friend class IChip<AmdChip<Id>>;

    [[nodiscard]] bool do_is_ready() const { return driver_.is_ready(); }
    [[nodiscard]] ChipMemory do_take(std::size_t bytes, MemoryUse use) {
        return driver_.take(bytes, use);
    }
    void do_give_back(const ChipMemory& memory) { driver_.give_back(memory); }
    [[nodiscard]] KernelId do_load(std::string_view name) { return driver_.load(name); }
    void do_launch(KernelId kernel, std::span<const ChipMemory> memory, const Workgroups& groups,
                   Order order) {
        driver_.launch(kernel, memory, groups, order);
    }
    void do_send() { driver_.send(); }
    [[nodiscard]] bool do_finish() { return driver_.finish(); }
    [[nodiscard]] bool do_is_idle() const { return driver_.is_idle(); }
    [[nodiscard]] double do_milliseconds() const { return driver_.milliseconds(); }

    AmdDriver driver_;
};

}  // namespace vw::physics
