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

/// In each picture one point of a square so wide is made anew. The near clouds move in from the side when the
/// player travels, so they are never older than a fifth of a second. The others may be three times as old.
constexpr std::array<unsigned int, VWKeptCloudLayers> kSquares{4, 8, 8};

/// Neighbours follow long after each other, so that no edge runs through the clouds.
simd_uint2 point_of_turn(unsigned int turn, unsigned int square) {
    constexpr std::array<simd_uint2, 4> kPoints{{{0, 0}, {1, 1}, {1, 0}, {0, 1}}};
    simd_uint2 point{0, 0};
    for (auto half = square / 2; half > 0; half /= 2) {
        point += kPoints[turn % 4] * half;
        turn /= 4;
    }
    return point;
}

}  // namespace

KeptCloudPictures::KeptCloudPictures(id<MTLDevice> device, id<MTLLibrary> library)
    : noise_(device, library),
      pipelines_{make_pipeline(device, library, @"keep_near_clouds"), make_pipeline(device, library, @"keep_far_clouds"),
                 make_pipeline(device, library, @"keep_high_clouds")},
      pictures_{make_picture(device, MTLPixelFormatRG8Unorm, VWNearCloudPoints, VWNearCloudPoints),
                make_picture(device, MTLPixelFormatRG8Unorm, VWFarCloudPoints, VWFarCloudPoints),
                make_picture(device, MTLPixelFormatR8Unorm, VWHighCloudPointsX, VWHighCloudPointsZ)} {}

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
    noise_.update(commands, scene.clouds, step);
    if (scene.clouds.cover <= 0.0F) {
        last_.reset();
        return;
    }
    const Moment now{scene.clouds, scene.middle_eye.xz + scene.clouds.pattern[0], step};
    const bool makes_all = has_jumped(now);
    last_ = now;
    const bool is_low = step == GraphicsStep::Low;
    VWKeepClouds keep{.clouds = now.clouds,
                      .sun_direction = scene.sun_direction,
                      .middle = now.middle,
                      .first = {0, 0},
                      .square = 1,
                      .near_steps = is_low ? 4 : VWLowCloudSteps,
                      .far_steps = is_low ? 3 : 4,
                      .shade_steps = is_low ? 2 : 3,
                      .high_steps = is_low ? 3 : VWHighCloudSteps};
    id<MTLComputeCommandEncoder> encoder = [commands computeCommandEncoder];
    encoder.label = @"Kept clouds";
    noise_.bind(encoder);
    ++turn_;
    for (std::size_t i = 0; i < pictures_.size(); ++i) {
        if (!makes_all) {
            keep.square = kSquares[i];
            keep.first = point_of_turn(turn_, keep.square);
        }
        [encoder setBytes:&keep length:sizeof(keep) atIndex:0];
        [encoder setComputePipelineState:pipelines_[i]];
        fill_picture(encoder, pictures_[i], keep.square);
    }
    [encoder endEncoding];
}

void KeptCloudPictures::bind(id<MTLRenderCommandEncoder> encoder) const {
    [encoder setFragmentTextures:pictures_.data() withRange:NSMakeRange(VWTextureIndexClouds, pictures_.size())];
}

}  // namespace vw::client
