#pragma once

#include <VWFrameTimes/Shaders/RecordedCall.hpp>

#import <Metal/Metal.h>

#include <cstdint>
#include <deque>

namespace vw::frame_times {

/// From the start of an encoder to its end.
struct RecordedStep {
    enum class Kind : std::uint8_t { Render, Compute, Copy };

    Kind kind = Kind::Render;
    MTLRenderPassDescriptor* pass = nil;
    std::deque<RecordedCall> calls{};
};

}  // namespace vw::frame_times
