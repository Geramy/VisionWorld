#pragma once

#include <VWClient/Performance/RoutePicture.hpp>

#include <cstdint>
#include <span>
#include <vector>

namespace vw::frame_times {

/// Looks for a line on the ground around somebody who walks. The kept pictures of the ground lie in
/// rings, and where one ends the next finer or coarser one begins. Fails when the ground is brighter,
/// darker, sharper or softer on one side of such an edge than on the other, compared with the same
/// ground without any kept pictures, which has no edges.
class LineCheck {
public:
    LineCheck(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources, client::RoutePicture::Size size);

    /// Prints a line for every edge on every kind of ground. `folder` gets the pictures, or is nil.
    [[nodiscard]] bool run(NSURL* folder);

private:
    /// What is seen of a band of the ground around the player, of one way to draw it.
    struct Look {
        double brightness = 0.0;
        /// From each pixel to those beside and below it.
        double contrast = 0.0;
    };
    struct Band {
        Look kept;
        Look worked_out;

        [[nodiscard]] double brightness() const { return kept.brightness / worked_out.brightness; }
        [[nodiscard]] double contrast() const { return kept.contrast / worked_out.contrast; }
    };
    using Pixels = std::vector<std::uint8_t>;

    [[nodiscard]] Pixels draw(const client::RouteStop& stop, client::FrameParts parts);
    void add(std::span<Band> bands, const client::RouteStop& stop, NSURL* picture);

    id<MTLCommandQueue> queue_;
    client::RoutePicture picture_;
    client::RoutePicture::Size size_;
};

}  // namespace vw::frame_times
