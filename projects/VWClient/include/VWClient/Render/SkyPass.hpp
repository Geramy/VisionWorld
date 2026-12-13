#pragma once

#include <VWClient/Render/PipelineFactory.hpp>

namespace vw::client {

/// Fills whatever the world left empty.
class SkyPass {
public:
    explicit SkyPass(const PipelineFactory& factory);

    void encode(id<MTLRenderCommandEncoder> encoder, bool is_painted) const;

private:
    PaintablePipeline pipeline_;
    id<MTLDepthStencilState> depth_;
};

}  // namespace vw::client
