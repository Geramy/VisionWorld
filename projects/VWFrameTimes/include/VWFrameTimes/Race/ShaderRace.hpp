#pragma once

#include <VWClient/Performance/RoutePicture.hpp>

#include <memory>
#include <string>
#include <vector>

namespace vw::frame_times {

/// Compares versions of the shaders on the route. They take turns picture by picture, as
/// the chip gets slower when it is warm or busy, and only neighbours are compared. The
/// version of now runs a second time under another name: how much that one seems to win or
/// lose is the noise, and a smaller gain says nothing.
class ShaderRace {
public:
    struct Entry {
        std::string name;
        id<MTLLibrary> library;
    };

    /// The first entry is the version of now.
    ShaderRace(id<MTLDevice> device, NSURL* resources, client::RoutePicture::Size size,
               const std::vector<Entry>& entries);

    /// A table of every version at every stop, and a verdict for each version.
    [[nodiscard]] std::string run(int rounds, client::FrameParts parts);

private:
    struct Runner {
        std::string name;
        std::unique_ptr<client::RoutePicture> picture;
    };

    /// Milliseconds for one picture.
    [[nodiscard]] double time(const Runner& runner, const client::RouteStop& stop,
                              client::FrameParts parts) const;
    /// The largest difference of any pixel from the version of now, from 0 to 255, for each.
    [[nodiscard]] std::vector<int> differences(const client::RouteStop& stop) const;

    id<MTLCommandQueue> queue_;
    std::vector<Runner> runners_;
};

}  // namespace vw::frame_times
