#pragma once

#import <Metal/Metal.h>

#include <cstddef>

namespace vw::frame_times {

/// What the processor tells the graphics chip to do.
struct DrawnWork {
    std::size_t draws = 0;
    std::size_t triangles = 0;
    /// Handed over together with the commands. What lies in buffers is not counted.
    std::size_t bytes = 0;
};

/// Passes everything on to `commands` and adds it to `work`, which must outlive the result.
/// It is slow, so nothing may be timed with it.
[[nodiscard]] id<MTLCommandBuffer> counted(id<MTLCommandBuffer> commands, DrawnWork& work);

}  // namespace vw::frame_times
