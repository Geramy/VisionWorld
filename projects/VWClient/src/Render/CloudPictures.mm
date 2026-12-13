#include <VWClient/Render/CloudPictures.hpp>

#include <VWClient/Render/FillPicture.hpp>
#include <VWClient/Render/KeptCloudsTypes.h>

#include <cmath>

namespace vw::client {
namespace {

/// See KeptCloudPictures::update for what is left without the finest.
std::uint32_t steps_of(std::size_t layer, bool has_finest) {
    constexpr std::uint32_t kFinest = 2;
    return (layer == 0 ? VWLowCloudSteps : VWHighCloudSteps) - (has_finest ? 0 : kFinest);
}

id<MTLTexture> make_layer(id<MTLDevice> device, std::size_t layer, std::uint32_t steps) {
    const bool is_low = layer == 0;
    const auto finest = steps - 1;
    MTLTextureDescriptor* descriptor = [MTLTextureDescriptor
        texture2DDescriptorWithPixelFormat:MTLPixelFormatRG16Unorm
                                     width:static_cast<NSUInteger>(is_low ? VWLowCloudCellsX : VWHighCloudCellsX) << finest
                                    height:static_cast<NSUInteger>(is_low ? VWLowCloudCellsZ : VWHighCloudCellsZ) << finest
                                 mipmapped:YES];
    descriptor.mipmapLevelCount = steps;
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

CloudPictures::CloudPictures(id<MTLDevice> device, id<MTLLibrary> library) : device_(device) {
    NSError* error = nil;
    pipeline_ = [device newComputePipelineStateWithFunction:[library newFunctionWithName:@"cloud_noise"]
                                                      error:&error];
    NSCAssert(pipeline_ != nil, @"There is no pipeline for clouds: %@", error);
    make(has_finest_);
}

void CloudPictures::make(bool has_finest) {
    has_finest_ = has_finest;
    pictures_.clear();
    for (std::uint32_t layer = 0; layer < layers_.size(); ++layer) {
        const auto steps = steps_of(layer, has_finest);
        layers_[layer] = make_layer(device_, layer, steps);
        for (std::uint32_t step = 0; step < steps; ++step) {
            pictures_.push_back({level_of(layers_[layer], steps - 1 - step), layer, step, {}});
        }
    }
}

void CloudPictures::update(id<MTLCommandBuffer> commands, const VWClouds& clouds, GraphicsStep wanted) {
    if (const bool has_finest = wanted != GraphicsStep::Low; has_finest != has_finest_) {
        make(has_finest);
    }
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
