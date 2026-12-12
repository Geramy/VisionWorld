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

    /// `people` holds `count` VWPerson from `offset` on.
    void update(id<MTLCommandBuffer> commands, id<MTLBuffer> people, std::size_t offset,
                std::size_t count, const VWSceneUniforms& scene);
    void bind(id<MTLRenderCommandEncoder> encoder) const;

private:
    id<MTLComputePipelineState> pipeline_;
    id<MTLBuffer> sunlight_;
};

}  // namespace vw::client
