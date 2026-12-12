#include <VWClient/Persona/FaceSight.hpp>

#include <algorithm>
#include <cmath>
#include <span>
#include <vector>

namespace vw::client {
namespace {

using Points = std::vector<CGPoint>;

/// In pixels, from the lower left corner.
Points points_of(VNFaceLandmarkRegion2D* region, CGSize size) {
    if (region == nil) {
        return {};
    }
    const auto* first = [region pointsInImageOfSize:size];
    return {first, first + region.pointCount};
}

CGPoint middle(std::span<const CGPoint> points) {
    CGPoint sum{0, 0};
    for (const auto& point : points) {
        sum.x += point.x;
        sum.y += point.y;
    }
    const auto count = static_cast<CGFloat>(std::max<std::size_t>(points.size(), 1));
    return {sum.x / count, sum.y / count};
}

float height(const Points& points) {
    if (points.empty()) {
        return 0.0F;
    }
    const auto [low, high] = std::ranges::minmax(points, {}, &CGPoint::y);
    return static_cast<float>(high.y - low.y);
}

/// The average of a small square. Only for upright pictures.
std::uint32_t color_at(CVPixelBufferRef picture, CGPoint place, CGFloat reach) {
    const auto wide = static_cast<std::ptrdiff_t>(CVPixelBufferGetWidth(picture));
    const auto high = static_cast<std::ptrdiff_t>(CVPixelBufferGetHeight(picture));
    const auto row_bytes = static_cast<std::ptrdiff_t>(CVPixelBufferGetBytesPerRow(picture));
    const auto left = static_cast<std::ptrdiff_t>(place.x - reach);
    const auto top = high - 1 - static_cast<std::ptrdiff_t>(place.y + reach);
    const auto side = std::max<std::ptrdiff_t>(static_cast<std::ptrdiff_t>(2 * reach), 1);
    if (left < 0 || top < 0 || left + side > wide || top + side > high) {
        return 0;
    }
    CVPixelBufferLockBaseAddress(picture, kCVPixelBufferLock_ReadOnly);
    const auto* bytes = static_cast<const std::uint8_t*>(CVPixelBufferGetBaseAddress(picture));
    std::uint64_t sums[3] = {};
    for (auto y = top; y < top + side; ++y) {
        for (auto x = left; x < left + side; ++x) {
            for (int color = 0; color < 3; ++color) {
                sums[color] += bytes[y * row_bytes + x * 4 + color];
            }
        }
    }
    CVPixelBufferUnlockBaseAddress(picture, kCVPixelBufferLock_ReadOnly);
    const auto count = static_cast<std::uint64_t>(side * side);
    return static_cast<std::uint32_t>((sums[2] / count) << 16U | (sums[1] / count) << 8U | sums[0] / count);
}

VNFaceObservation* largest_face(CVPixelBufferRef picture, CGImagePropertyOrientation orientation) {
    VNDetectFaceLandmarksRequest* request = [[VNDetectFaceLandmarksRequest alloc] init];
    VNImageRequestHandler* handler =
        [[VNImageRequestHandler alloc] initWithCVPixelBuffer:picture orientation:orientation options:@{}];
    if (![handler performRequests:@[ request ] error:nil]) {
        return nil;
    }
    VNFaceObservation* largest = nil;
    for (VNFaceObservation* face in request.results) {
        if (largest == nil || face.boundingBox.size.height > largest.boundingBox.size.height) {
            largest = face;
        }
    }
    return largest;
}

}  // namespace

std::optional<FaceSight> FaceSight::in(CVPixelBufferRef picture, CGImagePropertyOrientation orientation) {
    VNFaceLandmarks2D* marks = largest_face(picture, orientation).landmarks;
    if (marks == nil) {
        return std::nullopt;
    }
    const bool is_upright = orientation == kCGImagePropertyOrientationUp;
    const auto wide = static_cast<CGFloat>(CVPixelBufferGetWidth(picture));
    const auto high = static_cast<CGFloat>(CVPixelBufferGetHeight(picture));
    const auto size = orientation >= kCGImagePropertyOrientationLeftMirrored ? CGSizeMake(high, wide)
                                                                             : CGSizeMake(wide, high);
    const auto left_eye = points_of(marks.leftEye, size);
    const auto right_eye = points_of(marks.rightEye, size);
    const auto mouth = middle(points_of(marks.outerLips, size));
    const auto left = middle(left_eye);
    const auto right = middle(right_eye);
    const auto apart = std::hypot(left.x - right.x, left.y - right.y);
    if (left_eye.empty() || right_eye.empty() || apart < 1.0) {
        return std::nullopt;
    }
    const CGPoint between{(left.x + right.x) / 2, (left.y + right.y) / 2};
    const CGPoint up{(between.x - mouth.x), (between.y - mouth.y)};
    const auto reach = apart * 0.12;
    const auto on_cheek = [&](CGPoint eye) { return CGPoint{eye.x - up.x * 0.5, eye.y - up.y * 0.5}; };
    const std::uint32_t cheeks[2] = {color_at(picture, on_cheek(left), reach),
                                     color_at(picture, on_cheek(right), reach)};
    const auto mean = (cheeks[0] & 0xFEFEFEU) / 2 + (cheeks[1] & 0xFEFEFEU) / 2;
    return FaceSight{
        .points = marks.allPoints.pointCount,
        .mouth_open = height(points_of(marks.innerLips, size)) / static_cast<float>(apart),
        .eyes_open = (height(left_eye) + height(right_eye)) / 2 / static_cast<float>(apart),
        .forehead = is_upright ? color_at(picture, {between.x + up.x * 0.62, between.y + up.y * 0.62}, reach) : 0,
        .cheeks = is_upright ? mean : 0};
}

}  // namespace vw::client
