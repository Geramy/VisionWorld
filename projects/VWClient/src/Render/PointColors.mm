#include <VWClient/Render/PointColors.hpp>

#include <algorithm>

namespace vw::client {
namespace {

/// Only whole groups can be sent off in the simulator, so the last may reach past the end.
constexpr NSUInteger kGroup = 32;

}  // namespace

PointColors::PointColors(id<MTLDevice> device, id<MTLLibrary> library, const PictureLibrary& pictures)
    : pictures_(pictures), queue_([device newCommandQueue]) {
    NSError* error = nil;
    pipeline_ = [device newComputePipelineStateWithFunction:[library newFunctionWithName:@"point_colors"]
                                                      error:&error];
    NSCAssert(pipeline_ != nil, @"There is no pipeline for the colors of people: %@", error);
}

std::vector<PersonColors::Seen> PointColors::of(id<MTLBuffer> points, std::size_t count,
                                                std::span<const VWPersonSurface> surfaces) const {
    const auto groups = (count + kGroup - 1) / kGroup;
    id<MTLBuffer> found = [queue_.device newBufferWithLength:std::max<NSUInteger>(count, 1) * sizeof(simd_float4)
                                                     options:MTLResourceStorageModeShared];
    const auto number = static_cast<unsigned int>(count);
    id<MTLCommandBuffer> commands = [queue_ commandBuffer];
    id<MTLComputeCommandEncoder> encoder = [commands computeCommandEncoder];
    [encoder setComputePipelineState:pipeline_];
    [encoder setBuffer:points offset:0 atIndex:0];
    [encoder setBytes:surfaces.data() length:surfaces.size_bytes() atIndex:1];
    [encoder setBytes:&number length:sizeof(number) atIndex:2];
    [encoder setBuffer:found offset:0 atIndex:3];
    pictures_.bind(encoder);
    [encoder dispatchThreadgroups:MTLSizeMake(groups, 1, 1)
            threadsPerThreadgroup:MTLSizeMake(kGroup, 1, 1)];
    [encoder endEncoding];
    [commands commit];
    [commands waitUntilCompleted];
    const std::span all{static_cast<const simd_float4*>(found.contents), count};
    std::vector<PersonColors::Seen> seen(count);
    std::ranges::transform(all, seen.begin(), [](const simd_float4& color) {
        return PersonColors::Seen{{color.x, color.y, color.z}, color.w};
    });
    return seen;
}

}  // namespace vw::client
