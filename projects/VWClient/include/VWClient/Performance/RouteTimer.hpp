#pragma once

#include <VWClient/Performance/RoutePicture.hpp>
#include <VWClient/Performance/Yardstick.hpp>

#include <string>
#include <vector>

namespace vw::client {

/// Measures how long the graphics chip needs for each part of each stop. It draws many
/// pictures in a row, because a chip with little to do slows down and then takes as long
/// for little work as for much.
class RouteTimer {
public:
    struct Effort {
        /// Turns over the whole route. What disturbs one turn rarely disturbs them all.
        int turns = 5;
        int pictures = 8;
    };

    RouteTimer(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources,
               RoutePicture::Size size);

    /// A table with a line for each stop and part: the shortest time and the usual one, in
    /// milliseconds. Takes seconds and must not run on the thread that draws.
    [[nodiscard]] std::string run(Effort effort);

    [[nodiscard]] RoutePicture& picture() { return picture_; }
    [[nodiscard]] id<MTLCommandQueue> queue() const { return queue_; }

private:
    /// Adds the times of `pictures` in a row to `times`, in milliseconds each.
    template <typename Encode>
    void measure(int pictures, std::vector<double>& times, const Encode& encode) const;

    id<MTLCommandQueue> queue_;
    RoutePicture picture_;
    Yardstick yardstick_;
};

}  // namespace vw::client
