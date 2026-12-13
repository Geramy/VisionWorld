#include <VWFrameTimes/Check/GroundShadowCheck.hpp>

#include <algorithm>
#include <cstdio>
#include <cstdlib>

namespace vw::frame_times {

using client::FramePart;
using client::FrameParts;
using client::GraphicsStep;

namespace {

constexpr std::size_t kBytesPerPixel = 4;

int difference(const std::vector<std::uint8_t>& a, const std::vector<std::uint8_t>& b, std::size_t pixel) {
    int most = 0;
    for (std::size_t color = 0; color < 3; ++color) {
        most = std::max(most, std::abs(int{a[pixel + color]} - int{b[pixel + color]}));
    }
    return most;
}

}  // namespace

GroundShadowCheck::GroundShadowCheck(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources,
                                     client::RoutePicture::Size size)
    : queue_([device newCommandQueue]),
      picture_(device, library, resources, size) {}

GroundShadowCheck::Pixels GroundShadowCheck::draw(const client::RouteStop& stop, FrameParts parts,
                                                  GraphicsStep shadows) {
    picture_.choose(client::GraphicsChoice{}.with(client::GraphicsKind::Shadows, shadows));
    id<MTLCommandBuffer> commands = [queue_ commandBuffer];
    picture_.encode(commands, stop, parts);
    [commands commit];
    return picture_.targets().read(queue_);
}

bool GroundShadowCheck::run() {
    constexpr int kClearly = 8;
    /// Where hair ends, the ground behind it shines through, with its shadow.
    constexpr double kMostWrong = 0.002;
    constexpr auto kWorld =
        FrameParts::all().without(FramePart::Names).without(FramePart::Hud).without(FramePart::DarkEdges);
    constexpr auto kEmpty = kWorld.without(FramePart::People).without(FramePart::Things);
    bool is_good = true;
    for (const auto& stop : client::kRoute) {
        if ((stop.people == 0 && !stop.is_built_up) || stop.darkness > 0.0F) {
            continue;
        }
        const auto with = draw(stop, kWorld, GraphicsStep::Usual);
        const auto without = draw(stop, kWorld, GraphicsStep::Low);
        const auto empty = draw(stop, kEmpty, GraphicsStep::Low);
        std::size_t standing = 0;
        std::size_t wrong = 0;
        std::size_t shadows = 0;
        for (std::size_t i = 0; i < with.size(); i += kBytesPerPixel) {
            const bool is_changed = difference(with, without, i) > kClearly;
            if (difference(without, empty, i) > kClearly) {
                ++standing;
                wrong += is_changed ? 1 : 0;
            } else {
                shadows += is_changed ? 1 : 0;
            }
        }
        std::printf("%-12s %8zu pixels of people and things, %zu of them in a shadow, %zu on the ground\n", stop.name,
                    standing, wrong, shadows);
        is_good = is_good && shadows > 0 && static_cast<double>(wrong) < kMostWrong * static_cast<double>(standing);
    }
    return is_good;
}

}  // namespace vw::frame_times
