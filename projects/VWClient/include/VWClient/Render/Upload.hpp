#pragma once

#import <Metal/Metal.h>

#include <vector>

namespace vw::client {

/// A GPU buffer that holds a copy of `items`. Null when there are none. Lists of memory show `name`.
template <typename T>
id<MTLBuffer> upload(id<MTLDevice> device, const std::vector<T>& items, NSString* name = nil) {
    if (items.empty()) {
        return nil;
    }
    id<MTLBuffer> made = [device newBufferWithBytes:items.data()
                                             length:items.size() * sizeof(T)
                                            options:MTLResourceStorageModeShared];
    made.label = name;
    return made;
}

}  // namespace vw::client
