#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <optional>
#include <utility>

namespace vw::client {

/// Hands every value from one thread to one other, in order. Neither side ever waits for
/// the other. For values of which only the newest matters there is LatestValue.
template <typename T, std::size_t kCapacity = 16>
class Mailbox {
public:
    /// Only the writing thread may call this. False when the reader is too far behind; then
    /// the value is dropped.
    [[nodiscard]] bool post(T value) {
        const auto written = written_.load(std::memory_order_relaxed);
        if (written - read_.load(std::memory_order_acquire) == kCapacity) {
            return false;
        }
        slots_[written % kCapacity] = std::move(value);
        written_.store(written + 1, std::memory_order_release);
        return true;
    }

    /// Only the reading thread may call this. Empty when all was taken.
    [[nodiscard]] std::optional<T> take() {
        const auto read = read_.load(std::memory_order_relaxed);
        if (read == written_.load(std::memory_order_acquire)) {
            return std::nullopt;
        }
        std::optional<T> value{std::move(slots_[read % kCapacity])};
        read_.store(read + 1, std::memory_order_release);
        return value;
    }

private:
    std::array<T, kCapacity> slots_{};
    /// How many values there were, ever.
    std::atomic<std::size_t> written_{0};
    std::atomic<std::size_t> read_{0};
};

}  // namespace vw::client
