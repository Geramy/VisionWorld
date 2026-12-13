#pragma once

#import <Metal/Metal.h>

#include <cstddef>
#include <cstdint>

namespace vw::frame_times {

/// One thing that the app told an encoder, ready to be told again to another one.
struct RecordedCall {
    enum class Kind : std::uint8_t { Other, Pipeline, Depth, Draw, Dispatch };

    Kind kind = Kind::Other;
    NSInvocation* call = nil;
    /// What the call points to, as the app may have thrown it away since.
    NSData* bytes = nil;
    NSArray* objects = nil;
    /// The pipeline or depth state that it sets.
    id state = nil;
    /// Corners of all triangles of a draw, or points of a dispatch.
    std::size_t points = 0;

    /// The same call once more, with a copy of all that it points to.
    [[nodiscard]] static RecordedCall copy(NSInvocation* call);
};

}  // namespace vw::frame_times
