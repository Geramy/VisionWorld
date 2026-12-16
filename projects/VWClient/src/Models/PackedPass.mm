#include <VWClient/Models/PackedPass.hpp>

#include <VWClient/Render/ShaderTypes.h>

#include <algorithm>
#include <cstdint>

namespace vw::client {

PackedPass::PackedPass(const PipelineFactory& factory)
    : solid_(factory.make_pipeline(@"packed_vertex", @"packed_fragment", Blending::Opaque)),
      cut_(factory.make_pipeline(@"packed_vertex", @"packed_cut_fragment", Blending::Opaque)),
      see_through_(factory.make_pipeline(@"packed_vertex", @"packed_fragment", Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::TestAndWrite)),
      depth_behind_(factory.make_depth_state(DepthUse::TestOnly)) {}

void PackedPass::encode(id<MTLRenderCommandEncoder> encoder, const PackedModel& model,
                        const SceneGroup& things) const {
    encode(encoder, model, things, false);
}

void PackedPass::encode_see_through(id<MTLRenderCommandEncoder> encoder, const PackedModel& model,
                                    const SceneGroup& things) const {
    encode(encoder, model, things, true);
}

void PackedPass::encode_shadow_depth(id<MTLRenderCommandEncoder> encoder, const PackedModel& model,
                                     const SceneGroup& things) const {
    const auto& level = model.levels()[things.level];
    [encoder setVertexBuffer:level.points offset:0 atIndex:VWBufferIndexVertices];
    for (const auto& group : level.groups) {
        if (group.solidity == VWSeeThrough) {
            continue;
        }
        [encoder setCullMode:MTLCullModeNone];
        [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                            indexCount:group.corner_count
                             indexType:MTLIndexTypeUInt32
                           indexBuffer:level.corners
                     indexBufferOffset:group.first_corner * sizeof(std::uint32_t)
                         instanceCount:things.count
                            baseVertex:0
                          baseInstance:things.first];
    }
}

void PackedPass::encode(id<MTLRenderCommandEncoder> encoder, const PackedModel& model, const SceneGroup& things,
                        bool is_see_through) const {
    const auto& level = model.levels()[things.level];
    const auto is_meant = [&](const PackedModel::Group& group) {
        return (group.solidity == VWSeeThrough) == is_see_through;
    };
    if (std::ranges::none_of(level.groups, is_meant)) {
        return;
    }
    [encoder setDepthStencilState:is_see_through ? depth_behind_ : depth_];
    [encoder setFrontFacingWinding:MTLWindingCounterClockwise];
    [encoder setVertexBuffer:level.points offset:0 atIndex:VWBufferIndexVertices];
    [encoder setFragmentBuffer:model.materials() offset:0 atIndex:VWBufferIndexModel];
    for (const auto& group : level.groups) {
        if (!is_meant(group)) {
            continue;
        }
        [encoder setRenderPipelineState:is_see_through ? see_through_ : group.solidity == VWCut ? cut_ : solid_];
        [encoder setCullMode:group.has_two_sides ? MTLCullModeNone : MTLCullModeBack];
        [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                            indexCount:group.corner_count
                             indexType:MTLIndexTypeUInt32
                           indexBuffer:level.corners
                     indexBufferOffset:group.first_corner * sizeof(std::uint32_t)
                         instanceCount:things.count
                            baseVertex:0
                          baseInstance:things.first];
    }
    [encoder setCullMode:MTLCullModeNone];
}

}  // namespace vw::client
