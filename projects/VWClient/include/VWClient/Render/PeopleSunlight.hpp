#pragma once

#include <VWClient/Render/ShaderTypes.h>

#import <Metal/Metal.h>

#include <cstddef>

namespace vw::client {

/// How much sun comes through the clouds to each person. Worked out once for each of them
/// before the picture, as it is far too slow to do again for every point of their bodies.
class PeopleSunlight {
public:
    PeopleSunlight(id<MTLDevice> device, id<MTLLibrary> library);

    /// Writes it into the first `count` VWPerson of `people`. No other frame may read that
    /// buffer, or this one would wait until the other is drawn.
    void update(id<MTLCommandBuffer> commands, id<MTLBuffer> people, std::size_t count,
                const VWSceneUniforms& scene);

private:
    id<MTLComputePipelineState> pipeline_;
};

}  // namespace vw::client
