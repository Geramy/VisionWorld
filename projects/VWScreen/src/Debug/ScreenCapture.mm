#include <VWScreen/Debug/ScreenCapture.hpp>

#include <VWClient/Debug/PictureFile.hpp>

#include <cstring>
#include <vector>

namespace vw::client {
namespace {

/// Gives the land and the people time to arrive.
constexpr std::chrono::seconds kFirstAfter{12};
constexpr std::chrono::seconds kBetween{2};

NSInteger wanted() {
    return [NSUserDefaults.standardUserDefaults integerForKey:@"SaveFrames"];
}

}  // namespace

ScreenCapture::ScreenCapture(id<MTLDevice> device)
    : device_(device),
      frames_left_(wanted()),
      next_at_(std::chrono::steady_clock::now() + kFirstAfter) {}

bool ScreenCapture::is_wanted() {
    return wanted() > 0;
}

void ScreenCapture::encode(id<MTLCommandBuffer> commands, id<MTLTexture> color) {
    if (frames_left_ <= 0 || std::chrono::steady_clock::now() < next_at_) {
        return;
    }
    --frames_left_;
    next_at_ += kBetween;
    NSString* name = [NSString stringWithFormat:@"screen%ld", static_cast<long>(++frames_saved_)];
    const auto width = color.width;
    const auto height = color.height;
    const auto row = width * sizeof(PictureFile::Pixel);
    id<MTLBuffer> pixels = [device_ newBufferWithLength:row * height
                                                options:MTLResourceStorageModeShared];
    id<MTLBlitCommandEncoder> blit = [commands blitCommandEncoder];
    [blit copyFromTexture:color
                     sourceSlice:0
                     sourceLevel:0
                    sourceOrigin:MTLOriginMake(0, 0, 0)
                      sourceSize:MTLSizeMake(width, height, 1)
                        toBuffer:pixels
               destinationOffset:0
          destinationBytesPerRow:row
        destinationBytesPerImage:row * height];
    [blit endEncoding];
    [commands addCompletedHandler:^(id<MTLCommandBuffer>) {
      dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
        std::vector<PictureFile::Pixel> picture(width * height);
        std::memcpy(picture.data(), pixels.contents, row * height);
        PictureFile::write(picture, width, height, name);
      });
    }];
}

}  // namespace vw::client
