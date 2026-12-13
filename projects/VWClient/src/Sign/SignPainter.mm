#include <VWClient/Sign/SignPainter.hpp>

#include <algorithm>

namespace vw::client {
namespace {

constexpr std::size_t kSizes = 4;

}  // namespace

std::shared_ptr<const SignPicture> SignPainter::paint(CGImageRef image, float metres_wide) {
    if (image == nullptr) {
        return nullptr;
    }
    constexpr std::size_t kBytes = 4;
    auto picture = std::make_shared<SignPicture>();
    picture->width = CGImageGetWidth(image);
    picture->height = CGImageGetHeight(image);
    picture->metres_wide = metres_wide;
    picture->sizes = kSizes;

    const auto colors = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    for (std::size_t size = 0; size < kSizes; ++size) {
        const auto width = std::max<std::size_t>(picture->width >> size, 1);
        const auto height = std::max<std::size_t>(picture->height >> size, 1);
        const auto begin = picture->pixels.size();
        picture->pixels.resize(begin + width * height * kBytes);
        const auto context = CGBitmapContextCreate(
            picture->pixels.data() + begin, width, height, 8, width * kBytes, colors,
            static_cast<CGBitmapInfo>(kCGImageAlphaPremultipliedLast));
        CGContextSetInterpolationQuality(context, kCGInterpolationHigh);
        CGContextDrawImage(
            context, CGRectMake(0, 0, static_cast<CGFloat>(width), static_cast<CGFloat>(height)), image);
        CGContextRelease(context);
    }
    CGColorSpaceRelease(colors);
    return picture;
}

}  // namespace vw::client
