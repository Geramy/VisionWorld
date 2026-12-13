#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace vw::physics {

/// A kernel that a chip has loaded.
enum class KernelId : std::uint32_t { None = 0xFFFF'FFFF };

/// Who uses memory. It is all the same where processor and chip share theirs. A card has
/// its own, which the processor can fill but reads slowly.
enum class MemoryUse : std::uint8_t {
    FromProcessor,
    OnlyChip,
    ToProcessor,
};

/// Memory of a chip.
struct ChipMemory {
    /// Where the processor finds it.
    void* data = nullptr;
    std::size_t bytes = 0;
    /// Where the chip finds it.
    std::uint64_t address = 0;
    /// The number under which the chip keeps it.
    std::uint32_t number = 0;

    /// The same without the first `count` bytes, to give to a kernel.
    [[nodiscard]] ChipMemory after(std::size_t count) const {
        return {static_cast<std::byte*>(data) + count, bytes - count, address + count, number};
    }
};

/// Whether a launch reads what the launches before it wrote.
enum class Order : std::uint8_t { AfterAll, Beside };

/// Lanes of one workgroup of most kernels.
inline constexpr std::uint32_t kGroupLanes = 64;

struct Workgroups {
    std::uint32_t count = 0;
    /// Of each. It has to be what the kernel was written for.
    std::uint32_t lanes = kGroupLanes;
};

/// CRTP base of a graphics chip that runs kernels written in Loom. Derived provides:
///   static constexpr BackEndId kId;
///   bool do_is_ready() const;                        // false on a machine without this chip
///   ChipMemory do_take(std::size_t bytes, MemoryUse use);   // without data when none is left
///   void do_give_back(const ChipMemory& memory);
///   KernelId do_load(std::string_view name);
///   void do_launch(KernelId kernel, std::span<const ChipMemory> memory,
///                  const Workgroups& groups, Order order);
///   void do_send();                                  // sets going what was launched so far
///   bool do_finish();                                // false when the work failed or is late
///   bool do_is_idle();                               // nothing that was sent still runs
///   double do_milliseconds();                        // of the last work, by the chip's clock
/// Nothing runs before it is sent: one way there for many launches.
template <typename Derived>
class IChip {
public:
    [[nodiscard]] bool is_ready() const { return self().do_is_ready(); }
    [[nodiscard]] ChipMemory take(std::size_t bytes, MemoryUse use) {
        return self().do_take(bytes, use);
    }
    void give_back(const ChipMemory& memory) { self().do_give_back(memory); }
    [[nodiscard]] KernelId load(std::string_view name) { return self().do_load(name); }
    /// With a lane for each of `count` things.
    void launch(KernelId kernel, std::span<const ChipMemory> memory, std::size_t count,
                Order order = Order::AfterAll) {
        const auto groups = static_cast<std::uint32_t>((count + kGroupLanes - 1) / kGroupLanes);
        launch_groups(kernel, memory, {groups, kGroupLanes}, order);
    }
    void launch_groups(KernelId kernel, std::span<const ChipMemory> memory,
                       const Workgroups& groups, Order order = Order::AfterAll) {
        self().do_launch(kernel, memory, groups, order);
    }
    void send() { self().do_send(); }
    [[nodiscard]] bool finish() { return self().do_finish(); }
    [[nodiscard]] bool is_idle() { return self().do_is_idle(); }
    [[nodiscard]] double milliseconds() { return self().do_milliseconds(); }

protected:
    IChip() = default;
    ~IChip() = default;
    IChip(const IChip&) = default;
    IChip& operator=(const IChip&) = default;
    IChip(IChip&&) = default;
    IChip& operator=(IChip&&) = default;

private:
    [[nodiscard]] Derived& self() { return static_cast<Derived&>(*this); }
    [[nodiscard]] const Derived& self() const { return static_cast<const Derived&>(*this); }
};

}  // namespace vw::physics
