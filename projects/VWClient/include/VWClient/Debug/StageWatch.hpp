#pragma once

#include <VWClientCore/Timing/StageTally.hpp>

#import <QuartzCore/QuartzCore.h>

#include <utility>

namespace vw::client {

/// Measures the stages of one picture.
class StageWatch {
public:
    void begin() { since_ = CACurrentMediaTime(); }
    /// The stage ends and the next one begins.
    void end(FrameStage stage) {
        const auto now = CACurrentMediaTime();
        times_[static_cast<std::size_t>(stage)] += now - std::exchange(since_, now);
    }
    [[nodiscard]] StageTimes take() { return std::exchange(times_, {}); }

private:
    double since_ = 0.0;
    StageTimes times_{};
};

}  // namespace vw::client
