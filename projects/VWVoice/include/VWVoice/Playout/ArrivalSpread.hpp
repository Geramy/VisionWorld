#pragma once

#include <array>
#include <chrono>
#include <cstddef>

namespace vw::voice {

/// Learns from the last seconds of speech how unevenly packets arrive, and so how long one
/// has to wait before playing them.
class ArrivalSpread {
public:
    using Duration = std::chrono::steady_clock::duration;

    /// `lateness` is when a packet arrived less when it was recorded, from any fixed start.
    void add(Duration lateness);
    void clear() { count_ = 0; }

    /// When to play what was recorded at 0, on the same clock as `lateness`. Nearly all
    /// packets are there by then.
    [[nodiscard]] Duration play_at() const;
    /// The share of play_at() that was added because packets arrive unevenly.
    [[nodiscard]] Duration wait() const;

private:
    /// Two seconds of speech.
    static constexpr std::size_t kRemembered = 100;

    struct Extent {
        Duration earliest;
        Duration usual_latest;
    };
    [[nodiscard]] Extent extent() const;

    std::array<Duration, kRemembered> lateness_{};
    /// Packets since clear().
    std::size_t count_ = 0;
};

}  // namespace vw::voice
