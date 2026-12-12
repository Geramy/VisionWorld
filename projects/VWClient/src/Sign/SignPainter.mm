#include <VWClient/Sign/SignPainter.hpp>

namespace vw::client {

std::shared_ptr<const SignPicture> SignPainter::paint(CGImageRef image, float metres_wide) {
    if (image == nullptr) {
        return nullptr;
    }
    constexpr std::size_t kBytes = 4;
    auto picture = std::make_shared<SignPicture>();
    picture->width = CGImageGetWidth(image);
    picture->height = CGImageGetHeight(image);
    picture->metres_wide = metres_wide;
    picture->pixels.resize(picture->width * picture->height * kBytes);

    const auto colors = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    const auto context = CGBitmapContextCreate(
        picture->pixels.data(), picture->width, picture->height, 8, picture->width * kBytes, colors,
        static_cast<CGBitmapInfo>(kCGImageAlphaPremultipliedLast));
    CGContextDrawImage(context,
                       CGRectMake(0, 0, static_cast<CGFloat>(picture->width),
                                  static_cast<CGFloat>(picture->height)),
                       image);
    CGContextRelease(context);
    CGColorSpaceRelease(colors);
    return picture;
}

}  // namespace vw::client
