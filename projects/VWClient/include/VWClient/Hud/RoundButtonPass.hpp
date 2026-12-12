#pragma once

#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/ShaderTypes.h>

namespace vw::client {

/// Draws a round button that hangs in the world: a dark disc with the light rim of the
/// small map, and a symbol on it.
class RoundButtonPass {
public:
    explicit RoundButtonPass(const PipelineFactory& factory);

    void encode(id<MTLRenderCommandEncoder> encoder, const VWRoundButton& button) const;

private:
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
};

}  // namespace vw::client
