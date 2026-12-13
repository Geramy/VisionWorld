#pragma once

#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClientCore/Ownership/LandBorders.hpp>

#include <cstddef>

namespace vw::client {

/// Lights up the borders of a piece of land, as a low wall of light on the ground,
/// or the place that the player walks to.
class BorderPass {
public:
    static constexpr float kWallMetres = 1.6F;
    /// Low, as the player ends up in the middle of it.
    static constexpr float kMarkMetres = 0.25F;

    BorderPass(const PipelineFactory& factory, id<MTLDevice> device, float metres_high);

    /// `steps` may be null. The same steps are sent to the graphics processor once.
    void encode(id<MTLRenderCommandEncoder> encoder, const LandBorders::Steps& steps);

private:
    id<MTLDevice> device_;
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    LandBorders::Steps shown_;
    id<MTLBuffer> buffer_;
    std::size_t count_ = 0;
    float metres_high_;
};

}  // namespace vw::client
