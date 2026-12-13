#include <VWClient/Models/ModelPass.hpp>

#include <VWClient/Models/ModelShaderTypes.h>
#include <VWClient/Render/ShaderTypes.h>

#include <algorithm>
#include <cmath>

namespace vw::client {

ModelPass::ModelPass(const PipelineFactory& factory)
    : solid_(factory.make_pipeline(@"model_vertex", @"model_fragment", Blending::Opaque)),
      see_through_(factory.make_pipeline(@"model_vertex", @"model_fragment", Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::TestAndWrite)),
      depth_behind_(factory.make_depth_state(DepthUse::TestOnly)) {}

void ModelPass::encode(id<MTLRenderCommandEncoder> encoder, const Placed& model, simd_float3 eye,
                       const ViewBounds& bounds) const {
    encode(encoder, model, eye, bounds, false);
}

void ModelPass::encode_see_through(id<MTLRenderCommandEncoder> encoder, const Placed& model,
                                   simd_float3 eye, const ViewBounds& bounds) const {
    encode(encoder, model, eye, bounds, true);
}

std::size_t ModelPass::level_of(const Placed& model, simd_float3 eye) {
    // From so many times its own reach away, the next level looks the same; then twice as far.
    constexpr float kFinestWithin = 10.0F;
    const auto far = simd_distance(eye, model.middle) / (model.reach * kFinestWithin);
    const auto level = far <= 1.0F ? 0.0F : std::floor(std::log2(far)) + 1.0F;
    return std::min(static_cast<std::size_t>(level), model.drawing.levels.size() - 1);
}

void ModelPass::encode(id<MTLRenderCommandEncoder> encoder, const Placed& model, simd_float3 eye,
                       const ViewBounds& bounds, bool is_see_through) const {
    if (!bounds.may_see(model.middle - model.reach, model.middle + model.reach)) {
        return;
    }
    [encoder setRenderPipelineState:is_see_through ? see_through_ : solid_];
    [encoder setDepthStencilState:is_see_through ? depth_behind_ : depth_];
    [encoder setFrontFacingWinding:MTLWindingCounterClockwise];
    const auto& level = model.drawing.levels[level_of(model, eye)];
    [encoder setVertexBuffer:level.points offset:0 atIndex:VWBufferIndexVertices];
    [encoder setVertexBytes:&model.world_from_file length:sizeof(model.world_from_file) atIndex:VWBufferIndexModel];
    for (const auto& part : level.parts) {
        const auto& material = model.drawing.materials[part.material];
        if (material.is_see_through != is_see_through) {
            continue;
        }
        [encoder setCullMode:material.has_two_sides ? MTLCullModeNone : MTLCullModeBack];
        [encoder setFragmentBytes:&material.look length:sizeof(material.look) atIndex:VWBufferIndexModel];
        [encoder setFragmentTexture:material.colors atIndex:VWTextureIndexPicture];
        [encoder setFragmentTexture:material.slopes atIndex:VWTextureIndexSlopes];
        [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                            indexCount:part.corner_count
                             indexType:MTLIndexTypeUInt32
                           indexBuffer:level.corners
                     indexBufferOffset:part.first_corner * sizeof(std::uint32_t)];
    }
    [encoder setCullMode:MTLCullModeNone];
}

}  // namespace vw::client
