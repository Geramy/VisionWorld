#pragma once

#include <VWClient/Performance/EyeTargets.hpp>

#import <Metal/Metal.h>

namespace vw::frame_times {

/// Looks at far land of the real planet from a shore, from the foot of a mountain and from its top, and from places
/// along a walk. Tells how many corners it has, and fails when it does not look as with all of its corners.
class FarCheck {
public:
    /// `textures` holds the pictures of the ground.
    FarCheck(id<MTLDevice> device, id<MTLLibrary> library, NSURL* textures, client::EyeTargets::Size size)
        : device_(device), library_(library), textures_(textures), size_(size) {}

    /// `plan` is the file of the planet; see docs/Planet.md. Saves the pictures when there is a folder for them.
    [[nodiscard]] bool run(NSString* plan, NSURL* pictures) const;

private:
    id<MTLDevice> device_;
    id<MTLLibrary> library_;
    NSURL* textures_;
    client::EyeTargets::Size size_;
};

}  // namespace vw::frame_times
