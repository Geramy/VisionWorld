#pragma once

#include <VWFrameTimes/Shaders/RecordedStep.hpp>

#import <Metal/Metal.h>

#include <vector>

namespace vw::frame_times {

/// Writes down what is told to the graphics chip while it passes it on. Nothing may be timed meanwhile.
class CommandRecorder {
public:
    /// From now on all commands of `device` pass through here, also those that the app makes by itself.
    static void watch(id<MTLDevice> device);

    static void start();
    /// What was told since start(), in its order.
    [[nodiscard]] static std::vector<RecordedStep> stop();
};

}  // namespace vw::frame_times
