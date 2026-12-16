#pragma once

#include <VWClient/Models/PackedModel.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClientCore/Scene/SceneGroup.hpp>

#import <Metal/Metal.h>

namespace vw::client {

/// Draws models whose pictures are in the shared library, which must be bound, as must the
/// things with these models: those of a group at once.
class PackedPass {
public:
    explicit PackedPass(const PipelineFactory& factory);

    /// What nobody can look through.
    void encode(id<MTLRenderCommandEncoder> encoder, const PackedModel& model, const SceneGroup& things) const;
    /// The rest, after everything that is behind it.
    void encode_see_through(id<MTLRenderCommandEncoder> encoder, const PackedModel& model,
                            const SceneGroup& things) const;
    /// Depth-only draw of solid/cut groups into the directional 3D shadow map.
    void encode_shadow_depth(id<MTLRenderCommandEncoder> encoder, const PackedModel& model,
                             const SceneGroup& things) const;

private:
    void encode(id<MTLRenderCommandEncoder> encoder, const PackedModel& model, const SceneGroup& things,
                bool is_see_through) const;

    id<MTLRenderPipelineState> solid_;
    id<MTLRenderPipelineState> cut_;
    id<MTLRenderPipelineState> see_through_;
    id<MTLDepthStencilState> depth_;
    id<MTLDepthStencilState> depth_behind_;
};

}  // namespace vw::client
