#pragma once

#import <Metal/Metal.h>

#include <vector>

namespace vw::client {

/// A GPU buffer that holds a copy of `items`.
template <typename T>
id<MTLBuffer> upload(id<MTLDevice> device, const std::vector<T>& items) {
    return [device newBufferWithBytes:items.data()
                               length:items.size() * sizeof(T)
                              options:MTLResourceStorageModeShared];
}

}  // namespace vw::client
