#pragma once

#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/ShaderTypes.h>
#include <VWClientCore/World/AvatarPose.hpp>

#include <span>

namespace vw::client {

/// Draws the other players, each standing on the land with a soft shadow.
class AvatarPass {
public:
    AvatarPass(const PipelineFactory& factory, id<MTLDevice> device);

    void encode(id<MTLRenderCommandEncoder> encoder, std::span<const AvatarPose> poses) const;

private:
    [[nodiscard]] static VWAvatar place_on_land(const AvatarPose& pose);
    void draw_shadows(id<MTLRenderCommandEncoder> encoder, NSUInteger count) const;
    void draw_figures(id<MTLRenderCommandEncoder> encoder, NSUInteger count) const;

    id<MTLRenderPipelineState> figure_pipeline_;
    id<MTLRenderPipelineState> shadow_pipeline_;
    id<MTLDepthStencilState> figure_depth_;
    id<MTLDepthStencilState> shadow_depth_;
    id<MTLBuffer> vertices_;
    id<MTLBuffer> indices_;
    NSUInteger index_count_ = 0;
};

}  // namespace vw::client
