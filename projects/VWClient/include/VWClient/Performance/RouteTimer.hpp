#pragma once

#include <VWClient/Performance/RoutePicture.hpp>

#include <string>
#include <vector>

namespace vw::client {

/// Measures how long the graphics chip and the processor need for each part of each stop.
/// It draws many pictures in a row, because a chip with little to do slows down and then takes as long
/// for little work as for much.
class RouteTimer {
public:
    struct Effort {
        /// Turns over the whole route. What disturbs one turn rarely disturbs them all.
        int turns = 5;
        int pictures = 8;
        /// Of the route. All of them when it is empty.
        std::string stop{};
    };

    RouteTimer(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources,
               RoutePicture::Size size);

    /// In milliseconds for a picture.
    struct Times {
        std::vector<double> gpu;
        std::vector<double> cpu;
    };

    /// A table with a line for each stop and part: the shortest time and the usual one of
    /// each chip. Takes seconds and must not run on the thread that draws.
    [[nodiscard]] std::string run(Effort effort);

    [[nodiscard]] RoutePicture& picture() { return picture_; }
    [[nodiscard]] id<MTLCommandQueue> queue() const { return queue_; }

private:
    /// Adds the times of `pictures` in a row to `times`, in milliseconds each.
    template <typename Encode>
    void measure(int pictures, Times& times, const Encode& encode) const;

    id<MTLCommandQueue> queue_;
    RoutePicture picture_;
};

}  // namespace vw::client
