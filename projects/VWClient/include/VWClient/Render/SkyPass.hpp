#pragma once

#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClientCore/Graphics/GraphicsKind.hpp>

#include <array>

namespace vw::client {

/// Fills whatever the world left empty.
class SkyPass {
public:
    explicit SkyPass(const PipelineFactory& factory);

    void encode(id<MTLRenderCommandEncoder> encoder, GraphicsStep step, bool is_painted) const;

private:
    /// One for each step up to GraphicsStep::Usual.
    std::array<PaintablePipeline, 2> pipelines_;
    id<MTLDepthStencilState> depth_;
};

}  // namespace vw::client
