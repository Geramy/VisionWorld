#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <span>

namespace vw::voice {

/// Hands sound from the thread of the microphone to one other. Neither ever waits for the
/// other or takes memory.
class SampleRing {
public:
    /// A little over a third of a second at 48 kHz.
    static constexpr std::size_t kCapacity = 16'384;

    /// Only the writing thread may call this. What does not fit is lost.
    void write(std::span<const float> sound) {
        const auto written = written_.load(std::memory_order_relaxed);
        const auto free = kCapacity - (written - read_.load(std::memory_order_acquire));
        const auto count = std::min(free, sound.size());
        for (std::size_t i = 0; i < count; ++i) {
            samples_[(written + i) % kCapacity] = sound[i];
        }
        written_.store(written + count, std::memory_order_release);
    }

    /// Only the reading thread may call this. Returns how many samples `out` got.
    std::size_t read(std::span<float> out) {
        const auto read = read_.load(std::memory_order_relaxed);
        const auto count =
            std::min(out.size(), written_.load(std::memory_order_acquire) - read);
        for (std::size_t i = 0; i < count; ++i) {
            out[i] = samples_[(read + i) % kCapacity];
        }
        read_.store(read + count, std::memory_order_release);
        return count;
    }

private:
    std::array<float, kCapacity> samples_{};
    std::atomic<std::size_t> written_{0};
    std::atomic<std::size_t> read_{0};
};

}  // namespace vw::voice
