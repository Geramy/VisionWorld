#pragma once

#include <VWClient/Performance/RoutePicture.hpp>

#include <string>

namespace vw::frame_times {

/// Counts what each view of the route asks of both chips. Counts do not depend on how busy the
/// Mac is, so a small difference between two versions means something.
class RouteWork {
public:
    RouteWork(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources, client::RoutePicture::Size size);

    /// A line for each view, in the form of tools/performance/baseline/route.csv.
    [[nodiscard]] std::string run(client::FrameParts parts);

private:
    id<MTLCommandQueue> queue_;
    client::RoutePicture picture_;
};

}  // namespace vw::frame_times
