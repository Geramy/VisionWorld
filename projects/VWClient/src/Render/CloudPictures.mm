#include <VWClient/Render/CloudPictures.hpp>

#include <VWClient/Render/FillPicture.hpp>
#include <VWClient/Render/KeptCloudsTypes.h>

#include <cmath>

namespace vw::client {
namespace {

id<MTLTexture> make_layer(id<MTLDevice> device, std::size_t layer) {
    const bool is_low = layer == 0;
    constexpr auto kFinest = VWCloudPictureSteps - 1;
    MTLTextureDescriptor* descriptor = [MTLTextureDescriptor
        texture2DDescriptorWithPixelFormat:MTLPixelFormatRG16Unorm
                                     width:static_cast<NSUInteger>(is_low ? VWLowCloudCellsX : VWHighCloudCellsX) << kFinest
                                    height:static_cast<NSUInteger>(is_low ? VWLowCloudCellsZ : VWHighCloudCellsZ) << kFinest
                                 mipmapped:YES];
    descriptor.mipmapLevelCount = VWCloudPictureSteps;
    descriptor.usage = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite;
    descriptor.storageMode = MTLStorageModePrivate;
    id<MTLTexture> made = [device newTextureWithDescriptor:descriptor];
    made.label = is_low ? @"Low clouds" : @"High clouds";
    return made;
}

id<MTLTexture> level_of(id<MTLTexture> layer, NSUInteger level) {
    return [layer newTextureViewWithPixelFormat:layer.pixelFormat
                                    textureType:layer.textureType
                                         levels:NSMakeRange(level, 1)
                                         slices:NSMakeRange(0, 1)];
}

}  // namespace

CloudPictures::CloudPictures(id<MTLDevice> device, id<MTLLibrary> library) {
    NSError* error = nil;
    pipeline_ = [device newComputePipelineStateWithFunction:[library newFunctionWithName:@"cloud_noise"]
                                                      error:&error];
    NSCAssert(pipeline_ != nil, @"There is no pipeline for clouds: %@", error);
    for (std::uint32_t layer = 0; layer < layers_.size(); ++layer) {
        layers_[layer] = make_layer(device, layer);
        for (std::uint32_t step = 0; step < VWCloudPictureSteps; ++step) {
            pictures_.push_back({level_of(layers_[layer], VWCloudPictureSteps - 1 - step), layer, step, {}});
        }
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
        fill_picture(encoder, picture.numbers);
    }
    [encoder endEncoding];
}

void CloudPictures::bind(id<MTLComputeCommandEncoder> encoder) const {
    [encoder setTextures:layers_.data() withRange:NSMakeRange(VWKeepCloudsNoise, layers_.size())];
}

}  // namespace vw::client
