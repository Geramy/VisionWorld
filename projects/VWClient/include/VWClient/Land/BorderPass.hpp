#pragma once

#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClientCore/Ownership/LandBorders.hpp>

#include <cstddef>

namespace vw::client {

/// Lights up the borders of a piece of land, as a low wall of light on the ground.
class BorderPass {
public:
    BorderPass(const PipelineFactory& factory, id<MTLDevice> device);

    /// `steps` may be null. The same steps are sent to the graphics processor once.
    void encode(id<MTLRenderCommandEncoder> encoder, const LandBorders::Steps& steps);

private:
    id<MTLDevice> device_;
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    LandBorders::Steps shown_;
    id<MTLBuffer> buffer_;
    std::size_t count_ = 0;
};

}  // namespace vw::client
