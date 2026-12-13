#pragma once

#include <VWFrameTimes/Shaders/PipelineBook.hpp>

#import <Metal/Metal.h>

#include <string>

namespace vw::frame_times {

/// What the compiler says about each shader for the chip of this Mac, without drawing anything. The way
/// there is not documented, so it may be gone with the next macOS, and it must never get into an app.
class ShaderFacts {
public:
    /// A line for each vertex shader, pixel shader and kernel, with commas between. Only a line with # if
    /// this Mac does not tell.
    [[nodiscard]] static std::string table(id<MTLDevice> device, const PipelineBook& book);
};

}  // namespace vw::frame_times
