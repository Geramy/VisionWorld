#include <VWClient/Performance/Yardstick.hpp>

namespace vw::client {
namespace {

constexpr NSUInteger kThreads = 1024 * 1024;
constexpr NSUInteger kResults = 1024;

}  // namespace

Yardstick::Yardstick(id<MTLDevice> device, id<MTLLibrary> library)
    : pipeline_([device newComputePipelineStateWithFunction:[library newFunctionWithName:@"yardstick"]
                                                      error:nil]),
      result_([device newBufferWithLength:kResults * sizeof(float)
                                  options:MTLResourceStorageModePrivate]) {
    NSCAssert(pipeline_ != nil, @"The yardstick does not work");
}

void Yardstick::encode(id<MTLCommandBuffer> commands) const {
    id<MTLComputeCommandEncoder> encoder = [commands computeCommandEncoder];
    [encoder setComputePipelineState:pipeline_];
    [encoder setBuffer:result_ offset:0 atIndex:0];
    [encoder dispatchThreads:MTLSizeMake(kThreads, 1, 1)
        threadsPerThreadgroup:MTLSizeMake(pipeline_.maxTotalThreadsPerThreadgroup, 1, 1)];
    [encoder endEncoding];
}

}  // namespace vw::client
