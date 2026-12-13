#pragma once

#include <VWClient/Performance/RoutePicture.hpp>
#include <VWClientCore/Graphics/GraphicsChoice.hpp>

#include <cstdint>
#include <vector>

namespace vw::frame_times {

/// Fails when a shadow on the ground also darkens the people and things that stand on it. Shadows are
/// drawn after them and a little nearer to the eye than the ground; see GroundMask. Also fails when two
/// shadows that lie over each other are darker than one.
class GroundShadowCheck {
public:
    GroundShadowCheck(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources, client::RoutePicture::Size size);

    /// Prints a line for every view with people or things.
    [[nodiscard]] bool run();

private:
    using Pixels = std::vector<std::uint8_t>;

    [[nodiscard]] Pixels draw(const client::RouteStop& stop, client::FrameParts parts, client::GraphicsStep shadows);

    id<MTLCommandQueue> queue_;
    client::RoutePicture picture_;
};

}  // namespace vw::frame_times
