#include <VWClient/Render/CloudPictures.hpp>

#include <cmath>

namespace vw::client {
namespace {

id<MTLTexture> make_texture(id<MTLDevice> device, std::uint32_t layer, std::uint32_t step) {
    const bool is_low = layer == 0;
    MTLTextureDescriptor* descriptor = [MTLTextureDescriptor
        texture2DDescriptorWithPixelFormat:MTLPixelFormatRG16Unorm
                                     width:static_cast<NSUInteger>(is_low ? VWLowCloudCellsX : VWHighCloudCellsX) << step
                                    height:static_cast<NSUInteger>(is_low ? VWLowCloudCellsZ : VWHighCloudCellsZ) << step
                                 mipmapped:NO];
    descriptor.usage = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite;
    descriptor.storageMode = MTLStorageModePrivate;
    return [device newTextureWithDescriptor:descriptor];
}

}  // namespace

CloudPictures::CloudPictures(id<MTLDevice> device, id<MTLLibrary> library)
    : pipeline_([device newComputePipelineStateWithFunction:[library newFunctionWithName:@"cloud_noise"]
                                                      error:nil]) {
    NSCAssert(pipeline_ != nil, @"There is no pipeline for clouds");
    for (std::uint32_t i = 0; i < pictures_.size(); ++i) {
        const auto layer = i < VWLowCloudSteps ? 0U : 1U;
        const auto step = layer == 0 ? i : i - VWLowCloudSteps;
        pictures_[i] = {make_texture(device, layer, step), layer, step, {}};
    }
}

void CloudPictures::update(id<MTLCommandBuffer> commands, const VWClouds& clouds) {
    if (clouds.cover <= 0.0F) {
        return;
    }
    id<MTLComputeCommandEncoder> encoder = nil;
    for (auto& picture : pictures_) {
        const auto pace = picture.step + 1;
        const auto period = VWCloudChangePeriod * pace;
        const auto now = static_cast<std::uint32_t>(std::floor(clouds.change * static_cast<float>(pace))) % period;
        const Moment moment{clouds.seed + picture.layer * 31 + picture.step, now};
        if (picture.drawn == moment) {
            continue;
        }
        picture.drawn = moment;
        if (encoder == nil) {
            encoder = [commands computeCommandEncoder];
            encoder.label = @"Clouds";
            [encoder setComputePipelineState:pipeline_];
        }
        const VWCloudNoise noise{moment.seed, now, (now + 1) % period};
        [encoder setBytes:&noise length:sizeof(noise) atIndex:0];
        [encoder setTexture:picture.numbers atIndex:0];
        [encoder dispatchThreads:MTLSizeMake(picture.numbers.width, picture.numbers.height, 1)
            threadsPerThreadgroup:MTLSizeMake(pipeline_.threadExecutionWidth, 8, 1)];
    }
    [encoder endEncoding];
}

void CloudPictures::bind(id<MTLRenderCommandEncoder> encoder) const {
    for (NSUInteger i = 0; i < pictures_.size(); ++i) {
        [encoder setFragmentTexture:pictures_[i].numbers atIndex:VWTextureIndexClouds + i];
    }
}

}  // namespace vw::client
