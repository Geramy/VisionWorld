#pragma once

#include <VWClient/Render/FrameStart.hpp>

namespace vw::client {

/// Starts pictures early and as the system proposes in turn, 20 seconds each, until the log
/// of usual visits shows which way has fewer late ones.
class StartTrial {
public:
    [[nodiscard]] cp_time_t start_of(cp_frame_timing_t timing) const {
        return is_early_ ? FrameStart::early(timing) : FrameStart::usual(timing);
    }
    [[nodiscard]] const char* name(bool has_grown_row) const {
        if (has_grown_row) {
            return is_early_ ? "started early, grown row" : "started as proposed, grown row";
        }
        return is_early_ ? "started early" : "started as proposed";
    }

    /// A picture is seen at `shown_at`, in seconds. True when the next one starts the other way.
    bool follow(double shown_at) {
        constexpr double kTurnSeconds = 20.0;
        if (changed_at_ == 0.0) {
            changed_at_ = shown_at;
        }
        if (shown_at - changed_at_ < kTurnSeconds) {
            return false;
        }
        changed_at_ = shown_at;
        is_early_ = !is_early_;
        return true;
    }

private:
    double changed_at_ = 0.0;
    bool is_early_ = false;
};

}  // namespace vw::client
