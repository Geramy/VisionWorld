#include <VWClient/Things/ThingPass.hpp>

#include <VWClient/Render/ShaderTypes.h>

#include <algorithm>

namespace vw::client {

ThingPass::ThingPass(const PipelineFactory& factory, id<MTLDevice> device)
    : device_(device),
      pipeline_(factory.make_pipeline(@"thing_vertex", @"thing_fragment", Blending::Opaque)),
      depth_(factory.make_depth_state(DepthUse::TestAndWrite)),
      meshes_(device),
      shadows_(factory, device) {}

void ThingPass::prepare(const ThingsMoment& things, const wire::WorldPosition& origin, simd_float3 eye,
                        const ViewBounds& bounds, std::size_t slot) {
    slot_ = slot;
    placed_.update(things, origin, eye, bounds);
    count_ = 0;
    for (std::size_t number = 0; number < ThingMeshes::kCount; ++number) {
        count_ += placed_.with_mesh(number).size();
    }
    if (count_ == 0) {
        return;
    }
    auto& buffer = buffers_[slot_];
    if (buffer.length < count_ * sizeof(VWThing)) {
        constexpr std::size_t kFewest = 256;
        buffer = [device_ newBufferWithLength:std::max(kFewest, count_ * 2) * sizeof(VWThing)
                                      options:MTLResourceStorageModeShared];
    }
    auto* next = static_cast<VWThing*>(buffer.contents);
    for (std::size_t number = 0; number < ThingMeshes::kCount; ++number) {
        next = std::ranges::copy(placed_.with_mesh(number), next).out;
    }
}

void ThingPass::encode(id<MTLRenderCommandEncoder> encoder) const {
    if (count_ == 0) {
        return;
    }
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setFrontFacingWinding:MTLWindingCounterClockwise];
    [encoder setCullMode:MTLCullModeBack];
    [encoder setVertexBuffer:buffers_[slot_] offset:0 atIndex:VWBufferIndexThings];
    std::size_t first = 0;
    for (std::size_t number = 0; number < ThingMeshes::kCount; ++number) {
        const auto count = placed_.with_mesh(number).size();
        if (count == 0) {
            continue;
        }
        const auto& mesh = meshes_.at(number);
        [encoder setVertexBuffer:mesh.points offset:0 atIndex:VWBufferIndexVertices];
        [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                            indexCount:mesh.corner_count
                             indexType:MTLIndexTypeUInt16
                           indexBuffer:mesh.corners
                     indexBufferOffset:0
                         instanceCount:count
                            baseVertex:0
                          baseInstance:first];
        first += count;
    }
    [encoder setCullMode:MTLCullModeNone];
}

}  // namespace vw::client
