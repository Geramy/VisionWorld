#pragma once

#import <Metal/Metal.h>

#include <string>

namespace vw::measure {

/// Lists the pictures and buffers for the graphics chip by their labels. It notes each one when it
/// is made and forgets it when it is gone, so `begin` has to come before all others.
class MetalList {
public:
    static void begin(id<MTLDevice> device);
    /// The largest first, in megabytes. One without a label is named by its kind and size.
    [[nodiscard]] static std::string in_words(id<MTLDevice> device);
};

}  // namespace vw::measure
