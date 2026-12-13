#include <VWClient/Render/FillPicture.hpp>
#include <VWClient/Render/KeptCloudPictures.hpp>

#include <cmath>

namespace vw::client {
namespace {

id<MTLComputePipelineState> make_pipeline(id<MTLDevice> device, id<MTLLibrary> library, NSString* name) {
    NSError* error = nil;
    id<MTLComputePipelineState> made =
        [device newComputePipelineStateWithFunction:[library newFunctionWithName:name] error:&error];
    NSCAssert(made != nil, @"There is no pipeline for clouds: %@", error);
    return made;
}

id<MTLTexture> make_picture(id<MTLDevice> device, MTLPixelFormat format, NSUInteger width, NSUInteger height) {
    MTLTextureDescriptor* descriptor = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format
                                                                                          width:width
                                                                                         height:height
                                                                                      mipmapped:NO];
    descriptor.usage = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite;
    descriptor.storageMode = MTLStorageModePrivate;
    return [device newTextureWithDescriptor:descriptor];
}

/// A picture has so many parts each way, and one of them is made in a frame. So all are there after 0.7 seconds.
constexpr unsigned int kSides = 8;
constexpr unsigned int kParts = kSides * kSides;
/// For so many frames nothing is made after the pictures have changed places, as the chip may still read the old one.
constexpr unsigned int kPause = 2;

std::array<id<MTLTexture>, VWKeptCloudLayers> make_pictures(id<MTLDevice> device) {
    return {make_picture(device, MTLPixelFormatRG8Unorm, VWNearCloudPoints, VWNearCloudPoints),
            make_picture(device, MTLPixelFormatRG8Unorm, VWFarCloudPoints, VWFarCloudPoints),
            make_picture(device, MTLPixelFormatR8Unorm, VWHighCloudPointsX, VWHighCloudPointsZ)};
}

}  // namespace

KeptCloudPictures::KeptCloudPictures(id<MTLDevice> device, id<MTLLibrary> library)
    : noise_(device, library),
      pipelines_{make_pipeline(device, library, @"keep_near_clouds"), make_pipeline(device, library, @"keep_far_clouds"),
                 make_pipeline(device, library, @"keep_high_clouds")},
      pictures_{make_pictures(device), make_pictures(device)} {}

bool KeptCloudPictures::has_jumped(const Moment& now) const {
    // From one picture to the next. Beyond this, points of different age would show beside each other.
    constexpr float kMostMetres = 5.0F;
    constexpr float kMostChange = 0.001F;
    if (!last_ || last_->step != now.step || last_->clouds.seed != now.clouds.seed) {
        return true;
    }
    const auto moved = simd_abs(now.middle - last_->middle);
    return std::max(moved.x, moved.y) > kMostMetres || std::abs(now.clouds.change - last_->clouds.change) > kMostChange ||
           std::abs(now.clouds.cover - last_->clouds.cover) > kMostChange;
}

void KeptCloudPictures::update(id<MTLCommandBuffer> commands, const VWSceneUniforms& scene, GraphicsStep step) {
    noise_.update(commands, scene.clouds);
    if (scene.clouds.cover <= 0.0F) {
        last_.reset();
        return;
    }
    const Moment now{scene.clouds, scene.middle_eye.xz + scene.clouds.pattern[0], step};
    const bool makes_all = has_jumped(now);
    last_ = now;
    const bool is_low = step == GraphicsStep::Low;
    const VWKeepClouds keep{.clouds = now.clouds,
                            .sun_direction = scene.sun_direction,
                            .middle = now.middle,
                            .first = {0, 0},
                            .near_steps = is_low ? 4 : VWLowCloudSteps,
                            .far_steps = is_low ? 3 : 4,
                            .shade_steps = is_low ? 2 : 3,
                            .high_steps = is_low ? 3 : VWHighCloudSteps};
    if (makes_all) {
        make(commands, keep, 1, 0);
    } else if (frames_ >= kPause && frames_ < kPause + kParts) {
        make(commands, keep, kSides, frames_ - kPause);
    }
    ++frames_;
    if (makes_all || frames_ > kPause + kParts) {
        shown_ = 1 - shown_;
        frames_ = 0;
    }
}

void KeptCloudPictures::make(id<MTLCommandBuffer> commands, VWKeepClouds keep, unsigned int sides,
                             unsigned int part) const {
    id<MTLComputeCommandEncoder> encoder = [commands computeCommandEncoder];
    encoder.label = @"Kept clouds";
    noise_.bind(encoder);
    for (std::size_t i = 0; i < pipelines_.size(); ++i) {
        id<MTLTexture> picture = pictures_[1 - shown_][i];
        keep.first = {part % sides * static_cast<unsigned int>(picture.width / sides),
                      part / sides * static_cast<unsigned int>(picture.height / sides)};
        [encoder setBytes:&keep length:sizeof(keep) atIndex:0];
        [encoder setComputePipelineState:pipelines_[i]];
        fill_picture(encoder, picture, sides);
    }
    [encoder endEncoding];
}

void KeptCloudPictures::bind(id<MTLRenderCommandEncoder> encoder) const {
    const auto& shown = pictures_[shown_];
    [encoder setFragmentTextures:shown.data() withRange:NSMakeRange(VWTextureIndexClouds, shown.size())];
}

}  // namespace vw::client
