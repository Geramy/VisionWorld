#include <VWFrameTimes/Check/GroundCheck.hpp>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <tuple>

namespace vw::frame_times {

using client::FramePart;
using client::FrameParts;

GroundCheck::GroundCheck(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources,
                         client::RoutePicture::Size size)
    : queue_([device newCommandQueue]),
      picture_(device, library, resources, size) {}

GroundCheck::Pixels GroundCheck::draw(const client::RouteStop& stop, FrameParts parts) {
    id<MTLCommandBuffer> commands = [queue_ commandBuffer];
    picture_.encode(commands, stop, parts);
    [commands commit];
    return picture_.targets().read(queue_);
}

bool GroundCheck::run() {
    constexpr int kAllowedDifference = 2;
    constexpr auto kLand = FrameParts::all().without(FramePart::People);
    bool is_good = true;
    // The first picture of a program is a little different from all later ones.
    std::ignore = draw(client::kRoute.front(), kLand);
    for (const auto& stop : client::kRoute) {
        if (stop.land == client::RouteStop::Land::BuiltIn) {
            continue;
        }
        const auto whole = draw(stop, kLand.without(FramePart::SoftLand));
        const auto small = draw(stop, kLand);
        int most = 0;
        for (std::size_t i = 0; i < whole.size(); ++i) {
            most = std::max(most, std::abs(int{whole[i]} - int{small[i]}));
        }
        std::printf("%-12s at most %d of 255 apart\n", stop.name, most);
        is_good = is_good && most <= kAllowedDifference;
    }
    return is_good;
}

}  // namespace vw::frame_times
