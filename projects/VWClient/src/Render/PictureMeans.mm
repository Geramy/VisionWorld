#include <VWClient/Render/PictureMeans.hpp>

namespace vw::client {
namespace {

/// Only whole groups can be sent off in the simulator, so the last may reach past the end.
constexpr NSUInteger kGroup = 32;

NSUInteger groups_for(id<MTLTexture> shelf) {
    return (shelf.arrayLength + kGroup - 1) / kGroup;
}

}  // namespace

PictureMeans::PictureMeans(id<MTLDevice> device, id<MTLLibrary> library,
                           std::span<const id<MTLTexture>> shelves) {
    NSError* error = nil;
    id<MTLComputePipelineState> pipeline =
        [device newComputePipelineStateWithFunction:[library newFunctionWithName:@"picture_means"] error:&error];
    NSCAssert(pipeline != nil, @"There is no pipeline for the averages of pictures: %@", error);
    id<MTLCommandBuffer> commands = [[device newCommandQueue] commandBuffer];
    id<MTLComputeCommandEncoder> encoder = [commands computeCommandEncoder];
    [encoder setComputePipelineState:pipeline];
    std::vector<id<MTLBuffer>> found;
    for (id<MTLTexture> shelf : shelves) {
        if (shelf == nil) {
            found.push_back(nil);
            continue;
        }
        found.push_back([device newBufferWithLength:groups_for(shelf) * kGroup * sizeof(simd_float4)
                                            options:MTLResourceStorageModeShared]);
        [encoder setTexture:shelf atIndex:0];
        [encoder setBuffer:found.back() offset:0 atIndex:0];
        [encoder dispatchThreadgroups:MTLSizeMake(groups_for(shelf), 1, 1)
                threadsPerThreadgroup:MTLSizeMake(kGroup, 1, 1)];
    }
    [encoder endEncoding];
    [commands commit];
    [commands waitUntilCompleted];
    for (std::size_t i = 0; i < shelves.size(); ++i) {
        const auto* first = static_cast<const simd_float4*>(found[i].contents);
        means_.emplace_back(first, first + (found[i] == nil ? 0 : shelves[i].arrayLength));
    }
}

avatar::Vector3 PictureMeans::of(const VWPersonPicture& picture) const {
    if (picture.shelf >= means_.size() || picture.layer >= means_[picture.shelf].size()) {
        return {1.0F, 1.0F, 1.0F};
    }
    const auto& mean = means_[picture.shelf][picture.layer];
    return {mean.x, mean.y, mean.z};
}

}  // namespace vw::client
