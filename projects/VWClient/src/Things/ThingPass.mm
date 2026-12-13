#include <VWClient/Things/ThingPass.hpp>

#include <VWClient/Render/ShaderTypes.h>
#include <VWClient/Things/ThingShaderTypes.h>

#include <algorithm>
#include <cstddef>

namespace vw::client {

static_assert(sizeof(VWThing) == sizeof(SceneInstance) &&
              offsetof(VWThing, material) == offsetof(SceneInstance, record) &&
              offsetof(VWThing, turn) == offsetof(SceneInstance, turn) &&
              offsetof(VWThing, size) == offsetof(SceneInstance, size) &&
              offsetof(VWThing, color) == offsetof(SceneInstance, color));

ThingPass::ThingPass(const PipelineFactory& factory, id<MTLDevice> device)
    : pipeline_(factory.make_pipeline(@"thing_vertex", @"thing_fragment", Blending::Opaque)),
      depth_(factory.make_depth_state(DepthUse::TestAndWrite)),
      meshes_(device),
      shadows_(factory) {}

void ThingPass::prepare(const ThingsMoment& things, const Scene& scene, const SceneView& view,
                        FrameMemory& memory) {
    scene_.follow(things, scene.origin());
    list_.look(view);
    const auto count = list_.count();
    if (count == 0) {
        return;
    }
    const auto drawn = memory.take<SceneInstance>(count);
    list_.write(drawn.values);
    drawn_ = drawn.place;
}

void ThingPass::encode(id<MTLRenderCommandEncoder> encoder) const {
    if (list_.count() == 0) {
        return;
    }
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setFrontFacingWinding:MTLWindingCounterClockwise];
    [encoder setCullMode:MTLCullModeBack];
    drawn_.bind_to_vertices(encoder, VWBufferIndexThings);
    for (const auto& group : list_.groups()) {
        const auto* shape = scene_.shape_of(group.model);
        if (shape == nullptr) {
            continue;
        }
        const auto& mesh = meshes_.at(*shape, group.level);
        [encoder setVertexBuffer:mesh.points offset:0 atIndex:VWBufferIndexVertices];
        [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                            indexCount:mesh.corner_count
                             indexType:MTLIndexTypeUInt16
                           indexBuffer:mesh.corners
                     indexBufferOffset:0
                         instanceCount:group.count
                            baseVertex:0
                          baseInstance:group.first];
    }
    [encoder setCullMode:MTLCullModeNone];
}

}  // namespace vw::client
