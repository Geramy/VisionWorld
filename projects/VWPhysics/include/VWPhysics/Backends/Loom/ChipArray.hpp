#pragma once

#include <VWPhysics/Backends/Loom/IChip.hpp>

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <span>
#include <type_traits>

namespace vw::physics {

/// Things of one kind in the memory of a chip. It grows and never shrinks.
template <typename T, MemoryUse Use>
    requires std::is_trivially_copyable_v<T>
class ChipArray {
public:
    /// Whether there is room for so many now. What was in it may be gone.
    template <typename Chip>
    [[nodiscard]] bool make_room(Chip& chip, std::size_t count) {
        if (count * sizeof(T) > memory_.bytes) {
            if (memory_.data != nullptr) {
                chip.give_back(memory_);
            }
            memory_ = chip.take(std::max(count + count / 2, kFewest) * sizeof(T), Use);
        }
        return memory_.data != nullptr;
    }
    template <typename Chip>
        requires(Use == MemoryUse::FromProcessor)
    [[nodiscard]] bool copy(Chip& chip, std::span<const T> from) {
        if (!make_room(chip, from.size())) {
            return false;
        }
        if (!from.empty()) {
            std::memcpy(memory_.data, from.data(), from.size_bytes());
        }
        return true;
    }

    [[nodiscard]] T& operator[](std::size_t i) const
        requires(Use != MemoryUse::OnlyChip)
    {
        return static_cast<T*>(memory_.data)[i];
    }
    [[nodiscard]] const ChipMemory& memory() const { return memory_; }
    /// From the thing `i` on.
    [[nodiscard]] ChipMemory from(std::size_t i) const { return memory_.after(i * sizeof(T)); }

private:
    static constexpr std::size_t kFewest = 64;

    ChipMemory memory_;
};

}  // namespace vw::physics
