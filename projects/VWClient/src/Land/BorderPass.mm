#include <VWClient/Land/BorderPass.hpp>

#include <VWClient/Render/ShaderTypes.h>

#include <algorithm>
#include <iterator>
#include <vector>

namespace vw::client {

BorderPass::BorderPass(const PipelineFactory& factory, id<MTLDevice> device, float metres_high)
    : device_(device),
      pipeline_(factory.make_pipeline(@"border_vertex", @"border_fragment", Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::TestOnly)),
      metres_high_(metres_high) {}

void BorderPass::encode(id<MTLRenderCommandEncoder> encoder, const LandBorders::Steps& steps) {
    if (!steps || steps->empty()) {
        return;
    }
    if (shown_ != steps) {
        shown_ = steps;
        count_ = steps->size();
        std::vector<VWBorderStep> parts;
        parts.reserve(count_);
        std::ranges::transform(*steps, std::back_inserter(parts), [this](const auto& step) {
            return VWBorderStep{{step.from.x(), step.from.y(), step.from.z()},
                                {step.to.x(), step.to.y(), step.to.z()},
                                metres_high_};
        });
        buffer_ = [device_ newBufferWithBytes:parts.data()
                                       length:parts.size() * sizeof(VWBorderStep)
                                      options:MTLResourceStorageModeShared];
        buffer_.label = @"Land: borders";
    }
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setVertexBuffer:buffer_ offset:0 atIndex:VWBufferIndexBorder];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip
                vertexStart:0
                vertexCount:4
              instanceCount:count_];
}

}  // namespace vw::client
