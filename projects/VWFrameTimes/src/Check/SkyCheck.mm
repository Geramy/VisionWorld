#include <VWFrameTimes/Check/SkyCheck.hpp>

#include <algorithm>
#include <cstdio>
#include <cstdlib>

namespace vw::frame_times {

using client::FramePart;
using client::FrameParts;

SkyCheck::SkyCheck(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources,
                   client::RoutePicture::Size size)
    : queue_([device newCommandQueue]),
      picture_(device, library, resources, size) {}

SkyCheck::Pixels SkyCheck::draw(const client::RouteStop& stop, FrameParts parts) {
    id<MTLCommandBuffer> commands = [queue_ commandBuffer];
    picture_.encode(commands, stop, parts);
    [commands commit];
    return picture_.targets().read(queue_);
}

bool SkyCheck::run() {
    constexpr int kAllowedDifference = 2;
    constexpr std::size_t kBytesPerPixel = 4;
    constexpr auto kWorld = FrameParts::all().without(FramePart::Names).without(FramePart::Hud);
    bool is_good = true;
    for (const auto& stop : client::kRoute) {
        if (stop.people == 0 || stop.darkness > 0.0F) {
            continue;
        }
        const auto nothing = draw(stop, FrameParts::none());
        const auto land = draw(stop, FrameParts::only(FramePart::Land));
        const auto people = draw(stop, FrameParts::only(FramePart::People));
        const auto with = draw(stop, kWorld);
        const auto without = draw(stop, kWorld.without(FramePart::People));
        const auto is_same = [](const Pixels& a, const Pixels& b, std::size_t pixel, int allowed) {
            const auto at = static_cast<std::ptrdiff_t>(pixel * kBytesPerPixel);
            return std::equal(a.begin() + at, a.begin() + at + static_cast<std::ptrdiff_t>(kBytesPerPixel), b.begin() + at,
                              [allowed](int x, int y) { return std::abs(x - y) <= allowed; });
        };
        // The thin ends of dark hair and lashes show before the sky, but not before nothing, which is black.
        const auto is_at_somebody = [&](std::size_t pixel) {
            constexpr std::size_t kHair = 3;
            const auto all = nothing.size() / kBytesPerPixel;
            for (auto near = pixel - std::min(pixel, kHair); near <= std::min(pixel + kHair, all - 1); ++near) {
                if (!is_same(nothing, people, near, 0)) {
                    return true;
                }
            }
            return false;
        };
        std::size_t seen = 0;
        std::size_t wrong = 0;
        for (std::size_t i = 0; i < nothing.size() / kBytesPerPixel; ++i) {
            if (is_same(nothing, land, i, 0) && is_same(nothing, people, i, 0)) {
                ++seen;
                wrong += is_same(with, without, i, kAllowedDifference) || is_at_somebody(i) ? 0 : 1;
            }
        }
        std::printf("%-12s %8zu pixels of sky and sea beside %3zu people, %zu wrong\n", stop.name, seen,
                    stop.people, wrong);
        is_good = is_good && seen > 0 && wrong == 0;
    }
    return is_good;
}

}  // namespace vw::frame_times
