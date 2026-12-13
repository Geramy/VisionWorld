#pragma once

#import <Metal/Metal.h>

#include <string>

namespace vw::frame_times {

/// Counts what it asks of the processor to move the world on by one picture, without drawing it:
/// the player stands and walks, on open land and in a town. Only the work of one thread counts,
/// so it does not matter how busy the Mac is. There are no other people.
class MovingWork {
public:
    MovingWork(id<MTLDevice> device, id<MTLLibrary> library) : device_(device), library_(library) {}

    /// A line for each case, in the form of tools/performance/baseline/moving.csv.
    [[nodiscard]] std::string run() const;

private:
    id<MTLDevice> device_;
    id<MTLLibrary> library_;
};

}  // namespace vw::frame_times
