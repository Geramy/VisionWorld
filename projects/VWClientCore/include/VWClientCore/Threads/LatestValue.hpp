#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <utility>

namespace vw::client {

/// Hands the newest value from one thread to one other. Neither side ever waits
/// for the other: a value that was not taken in time is replaced.
template <typename T>
class LatestValue {
public:
    /// Only the writing thread may call this.
    void publish(T value) {
        slots_[writing_] = std::move(value);
        writing_ = waiting_.exchange(writing_ | kIsNew, std::memory_order_acq_rel) & kSlot;
    }

    /// Only the reading thread may call this. Null when nothing new has come. The
    /// value stays valid until the next call, and whoever took it may empty it: otherwise
    /// it stays in memory until newer ones have come.
    [[nodiscard]] T* take() {
        if ((waiting_.load(std::memory_order_relaxed) & kIsNew) == 0) {
            return nullptr;
        }
        reading_ = waiting_.exchange(reading_, std::memory_order_acq_rel) & kSlot;
        return &slots_[reading_];
    }

private:
    static constexpr std::uint32_t kSlot = 3;
    static constexpr std::uint32_t kIsNew = 4;

    /// One being written, one waiting and one being read.
    std::array<T, 3> slots_{};
    std::uint32_t writing_ = 0;
    std::atomic<std::uint32_t> waiting_{1};
    std::uint32_t reading_ = 2;
};

}  // namespace vw::client
