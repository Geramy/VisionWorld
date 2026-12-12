#pragma once

#include <VWClient/Map/MapShaderTypes.h>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClientCore/Map/MapMarks.hpp>

#include <span>

namespace vw::client {

/// Draws a round map: the land on it, then the marks.
class MapDiscPass {
public:
    MapDiscPass(const PipelineFactory& factory, DepthUse depth);

    void encode(id<MTLRenderCommandEncoder> encoder, const VWMapDisc& disc, id<MTLTexture> land,
                std::span<const MapMark> marks) const;

private:
    id<MTLRenderPipelineState> disc_pipeline_;
    id<MTLRenderPipelineState> mark_pipeline_;
    id<MTLDepthStencilState> depth_;
};

}  // namespace vw::client
