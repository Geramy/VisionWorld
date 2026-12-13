#pragma once

#include <VWClient/Performance/RoutePicture.hpp>

#include <cstdint>
#include <vector>

namespace vw::frame_times {

/// Fails when land that is drawn with the smaller shader, as it can have no bare rock, looks
/// different from the same land with the shader for everything.
class GroundCheck {
public:
    GroundCheck(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources, client::RoutePicture::Size size);

    /// Prints a line for every view of the server's land.
    [[nodiscard]] bool run();

private:
    using Pixels = std::vector<std::uint8_t>;

    [[nodiscard]] Pixels draw(const client::RouteStop& stop, client::FrameParts parts);

    id<MTLCommandQueue> queue_;
    client::RoutePicture picture_;
};

}  // namespace vw::frame_times
