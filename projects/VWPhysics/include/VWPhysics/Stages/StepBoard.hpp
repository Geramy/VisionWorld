#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <thread>

namespace vw::physics {

/// Tells the threads of a team which step of their job is being done and hands out its
/// pieces. Whoever is there takes them, and the next step opens when they are all done. So
/// nobody waits for a thread that has not got a piece, which may be without a core just now.
class StepBoard {
public:
    /// Before a team begins.
    void clear() {
        done_.store(0, std::memory_order_relaxed);
        now_.store(0, std::memory_order_relaxed);
    }

    /// Takes a piece of `step`. False when there is none left.
    [[nodiscard]] bool take(std::uint32_t step, std::uint32_t pieces, std::uint32_t& piece) {
        auto now = now_.load(std::memory_order_acquire);
        while (step_of(now) == step && piece_of(now) < pieces) {
            if (now_.compare_exchange_weak(now, now + 1, std::memory_order_acquire)) {
                piece = piece_of(now);
                return true;
            }
        }
        return false;
    }

    /// After each piece. The last one opens the next step.
    void finish_piece(std::uint32_t step, std::uint32_t pieces) {
        if (done_.fetch_add(1, std::memory_order_acq_rel) + 1 == pieces) {
            done_.store(0, std::memory_order_relaxed);
            now_.store(std::uint64_t{step + 1} << 32U, std::memory_order_release);
        }
    }

    /// Returns when all pieces of `step` are done, and what they did can be seen.
    void wait_for(std::uint32_t step) const {
        constexpr int kPatience = 4000;
        for (int looks = 0; step_of(now_.load(std::memory_order_acquire)) == step; ++looks) {
            if (looks > kPatience) {
                // Not yield: macOS lets a thread that yields wait for milliseconds when the
                // cores are busy.
                std::this_thread::sleep_for(std::chrono::microseconds{20});
            }
        }
    }

private:
    [[nodiscard]] static std::uint32_t step_of(std::uint64_t now) {
        return static_cast<std::uint32_t>(now >> 32U);
    }
    [[nodiscard]] static std::uint32_t piece_of(std::uint64_t now) {
        return static_cast<std::uint32_t>(now);
    }

    /// The step in the upper half, its next piece in the lower one.
    alignas(64) std::atomic<std::uint64_t> now_{0};
    alignas(64) std::atomic<std::uint32_t> done_{0};
};

}  // namespace vw::physics
