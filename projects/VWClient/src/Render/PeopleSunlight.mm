#include <VWClient/Render/PeopleSunlight.hpp>

#include <VWClient/Render/PeoplePass.hpp>
#include <VWClient/Render/PeopleShaderTypes.h>

namespace vw::client {
namespace {

/// Only whole groups can be sent off in the simulator, so the last may reach past `count`.
constexpr std::size_t kGroup = 32;
static_assert(PeoplePass::kMaxPeople % kGroup == 0);

}  // namespace

PeopleSunlight::PeopleSunlight(id<MTLDevice> device, id<MTLLibrary> library)
    : sunlight_([device newBufferWithLength:sizeof(float) * PeoplePass::kMaxPeople
                                    options:MTLResourceStorageModePrivate]) {
    NSError* error = nil;
    pipeline_ = [device newComputePipelineStateWithFunction:[library newFunctionWithName:@"people_sunlight"]
                                                      error:&error];
    NSCAssert(pipeline_ != nil, @"There is no pipeline for the sunlight on people: %@", error);
}

void PeopleSunlight::update(id<MTLCommandBuffer> commands, id<MTLBuffer> people, std::size_t offset,
                            std::size_t count, const VWSceneUniforms& scene) {
    if (count == 0) {
        return;
    }
    id<MTLComputeCommandEncoder> encoder = [commands computeCommandEncoder];
    encoder.label = @"Sunlight on people";
    [encoder setComputePipelineState:pipeline_];
    [encoder setBuffer:people offset:offset atIndex:VWPeopleBufferPeople];
    [encoder setBuffer:sunlight_ offset:0 atIndex:VWPeopleBufferSunlight];
    [encoder setBytes:&scene length:sizeof(scene) atIndex:VWBufferIndexScene];
    [encoder dispatchThreadgroups:MTLSizeMake((count + kGroup - 1) / kGroup, 1, 1)
            threadsPerThreadgroup:MTLSizeMake(kGroup, 1, 1)];
    [encoder endEncoding];
}

void PeopleSunlight::bind(id<MTLRenderCommandEncoder> encoder) const {
    [encoder setVertexBuffer:sunlight_ offset:0 atIndex:VWPeopleBufferSunlight];
}

}  // namespace vw::client
