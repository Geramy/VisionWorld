#pragma once

#import <Metal/Metal.h>

#include <cstddef>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

namespace vw::frame_times {

/// One thing that the app told an encoder, ready to be told again to another one.
struct RecordedCall {
    enum class Kind : std::uint8_t { Other, Pipeline, Depth, Draw, Dispatch, Scissor };

    Kind kind = Kind::Other;
    NSInvocation* call = nil;
    /// What the call points to, as the app may have thrown it away since.
    NSData* bytes = nil;
    NSArray* objects = nil;
    /// The pipeline or depth state that it sets.
    id state = nil;
    /// Corners of all triangles of a draw, or points of a dispatch.
    std::size_t points = 0;
};

/// From the start of an encoder to its end.
struct RecordedStep {
    enum class Kind : std::uint8_t { Render, Compute, Copy };

    Kind kind = Kind::Render;
    MTLRenderPassDescriptor* pass = nil;
    std::deque<RecordedCall> calls{};
};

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
