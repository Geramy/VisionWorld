#pragma once

#include <VWShared/Core/TickClock.hpp>

#include <cstdint>
#include <optional>

namespace vw::client {

/// Writes into the log what became of a press on the microphone: how soon it was open, how
/// loud it was and how much went out, and never what was said.
class MicrophoneLog {
public:
    void press(bool is_on, TimePoint now);
    /// Call it often. `packets` is how many were sent ever.
    void note(bool is_open, float loudness, std::uint64_t packets, TimePoint now);

private:
    void write(const char* what, std::uint64_t packets, TimePoint now);

    std::optional<TimePoint> pressed_at_;
    bool was_open_ = false;
    TimePoint opened_at_{};
    TimePoint next_note_{};
    std::uint64_t packets_before_ = 0;
    float loudest_ = 0.0F;
};

}  // namespace vw::client
