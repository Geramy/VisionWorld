#include <VWClient/Debug/FrameCapture.hpp>

#include <VWClient/App/LaunchSetting.hpp>
#include <VWClient/Debug/FramePicture.hpp>

namespace vw::client {
namespace {

/// Gives head tracking and the window time to settle.
constexpr std::chrono::seconds kFirstAfter{5};
constexpr std::chrono::seconds kBetween{2};

NSUInteger pixel_bytes_of(id<MTLTexture> texture) {
    switch (texture.pixelFormat) {
    case MTLPixelFormatR8Uint:
        return 1;
    case MTLPixelFormatR16Uint:
        return 2;
    default:
        return 4;
    }
}

NSUInteger row_bytes_of(id<MTLTexture> texture) {
    // Copies need 256-byte rows.
    return (texture.width * pixel_bytes_of(texture) + 255) / 256 * 256;
}

id<MTLBuffer> copy(id<MTLBlitCommandEncoder> blit, id<MTLDevice> device, id<MTLTexture> texture,
                   NSUInteger slice) {
    const auto row_bytes = row_bytes_of(texture);
    id<MTLBuffer> pixels = [device newBufferWithLength:row_bytes * texture.height
                                               options:MTLResourceStorageModeShared];
    const bool has_mask = texture.pixelFormat == MTLPixelFormatDepth32Float_Stencil8;
    [blit copyFromTexture:texture
                     sourceSlice:slice
                     sourceLevel:0
                    sourceOrigin:MTLOriginMake(0, 0, 0)
                      sourceSize:MTLSizeMake(texture.width, texture.height, 1)
                        toBuffer:pixels
               destinationOffset:0
          destinationBytesPerRow:row_bytes
        destinationBytesPerImage:row_bytes * texture.height
                         options:has_mask ? MTLBlitOptionDepthFromDepthStencil : MTLBlitOptionNone];
    return pixels;
}

}  // namespace

FrameCapture::FrameCapture(id<MTLDevice> device)
    : device_(device),
      frames_left_([@(LaunchSetting::text("SaveFrames", "0").c_str()) integerValue]),
      next_at_(std::chrono::steady_clock::now() + kFirstAfter) {}

void FrameCapture::encode(id<MTLCommandBuffer> commands, cp_drawable_t drawable) {
    if (frames_left_ <= 0 || std::chrono::steady_clock::now() < next_at_) {
        return;
    }
    --frames_left_;
    ++frames_saved_;
    next_at_ += kBetween;
    for (std::size_t view = 0; view < cp_drawable_get_view_count(drawable); ++view) {
        save_view(commands, drawable, view,
                  [NSString stringWithFormat:@"frame%ld-eye%zu", frames_saved_, view]);
    }
}

void FrameCapture::save_view(id<MTLCommandBuffer> commands, cp_drawable_t drawable,
                             std::size_t view, NSString* name) const {
    const auto map = cp_view_get_view_texture_map(cp_drawable_get_view(drawable, view));
    const auto texture_index = cp_view_texture_map_get_texture_index(map);
    const auto slice = cp_view_texture_map_get_slice_index(map);
    id<MTLTexture> color = cp_drawable_get_color_texture(drawable, texture_index);
    id<MTLTexture> depth = cp_drawable_get_depth_texture(drawable, texture_index);

    id<MTLTexture> gaze = cp_drawable_get_tracking_areas_texture_count(drawable) > texture_index
                              ? cp_drawable_get_tracking_areas_texture(drawable, texture_index)
                              : nil;

    id<MTLBlitCommandEncoder> blit = [commands blitCommandEncoder];
    const FramePicture picture{
        .color = copy(blit, device_, color, slice),
        .depth = copy(blit, device_, depth, slice),
        .row_bytes = row_bytes_of(color),
        .width = color.width,
        .height = color.height,
        .rates = cp_drawable_get_rasterization_rate_map_count(drawable) > texture_index
                     ? cp_drawable_get_rasterization_rate_map(drawable, texture_index)
                     : nil,
        .rate_layer = slice,
        .gaze = gaze != nil ? copy(blit, device_, gaze, slice) : nil,
        .gaze_row_bytes = gaze != nil ? row_bytes_of(gaze) : 0,
        .gaze_pixel_bytes = gaze != nil ? pixel_bytes_of(gaze) : 0,
    };
    [blit endEncoding];

    [commands addCompletedHandler:^(id<MTLCommandBuffer>) {
      dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
        picture.save(name);
      });
    }];
}

}  // namespace vw::client
