#pragma once

#include <VWClient/Render/PipelineFactory.hpp>

namespace vw::client {

/// Draws the sea over the land already drawn.
class WaterPass {
public:
    explicit WaterPass(const PipelineFactory& factory);

    void encode(id<MTLRenderCommandEncoder> encoder) const;

private:
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
};

}  // namespace vw::client
