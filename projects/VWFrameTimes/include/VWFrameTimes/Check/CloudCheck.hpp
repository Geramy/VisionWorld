#pragma once

#import <Metal/Metal.h>

namespace vw::frame_times {

/// Fails when the sky with clouds that were kept from picture to picture is not the one with clouds that are made
/// now: while wind and player move, after the scene began somewhere else, and after the weather or the place jumped.
class CloudCheck {
public:
    CloudCheck(id<MTLDevice> device, id<MTLLibrary> library) : device_(device), library_(library) {}

    [[nodiscard]] bool run() const;

private:
    id<MTLDevice> device_;
    id<MTLLibrary> library_;
};

}  // namespace vw::frame_times
