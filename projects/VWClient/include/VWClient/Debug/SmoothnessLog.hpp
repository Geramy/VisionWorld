#pragma once

#include <VWClientCore/Timing/FrameTally.hpp>

namespace vw::client {

/// Writes into startup.log how evenly the frames came: after 20 seconds, then every
/// minute, and when the world closes or pauses. Uneven ones make people feel sick.
class SmoothnessLog {
public:
    /// A frame the player sees at `shown_at`, in seconds.
    void add(double shown_at);
    /// No more frames for now.
    void finish();

private:
    FrameTally frames_;
    double started_at_ = 0.0;
    double shown_at_ = 0.0;
    bool is_first_ = true;
};

}  // namespace vw::client
