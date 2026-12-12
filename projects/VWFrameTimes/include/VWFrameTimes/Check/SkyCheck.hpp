#pragma once

#include <VWClient/Performance/RoutePicture.hpp>

#include <cstdint>
#include <vector>

namespace vw::frame_times {

/// Fails when people change the sky or the sea that is seen beside them. They are drawn in
/// between, so whatever they leave behind for the graphics chip would show there.
class SkyCheck {
public:
    SkyCheck(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources, client::RoutePicture::Size size);

    /// Prints a line for every view with people.
    [[nodiscard]] bool run();

private:
    using Pixels = std::vector<std::uint8_t>;

    [[nodiscard]] Pixels draw(const client::RouteStop& stop, client::FrameParts parts);

    id<MTLCommandQueue> queue_;
    client::RoutePicture picture_;
};

}  // namespace vw::frame_times
