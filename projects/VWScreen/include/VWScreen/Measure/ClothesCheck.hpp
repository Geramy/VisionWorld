#pragma once

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

namespace vw::measure {

/// Whether clothes are read once somebody wears them, and not before.
struct ClothesCheck {
    /// For ctest, when there are no people to look at.
    static constexpr int kSkipped = 77;

    /// What the program returns.
    [[nodiscard]] static int run(id<MTLDevice> device, id<MTLLibrary> shaders, NSURL* people);
};

}  // namespace vw::measure
