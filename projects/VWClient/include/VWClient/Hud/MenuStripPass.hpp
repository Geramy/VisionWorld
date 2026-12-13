#pragma once

#include <VWClient/Hud/ViewPlace.hpp>
#include <VWClient/Render/PipelineFactory.hpp>

namespace vw::client {

/// Draws the dark strip with round ends behind the buttons of an open bar, so that their names
/// can be read before grass and snow.
class MenuStripPass {
public:
    explicit MenuStripPass(const PipelineFactory& factory);

    /// Both are buttons in the view, the first and the last, with `radius` in metres.
    void encode(id<MTLRenderCommandEncoder> encoder, const ViewPlace& first, const ViewPlace& last,
                float radius, float opacity) const;

private:
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
};

}  // namespace vw::client
