#pragma once

#include <VWClient/Performance/RoutePicture.hpp>
#include <VWFrameTimes/Check/MeasuredPicture.hpp>

#include <map>
#include <string>

namespace vw::frame_times {

/// Fails when a view of the route is expected to take too long on a headset, or clearly
/// longer than it did before. See HeadsetPace for how far that can be trusted.
class PaceCheck {
public:
    enum class Verdict { Good, TooSlow, MacTooBusy };

    /// How long each view took compared with MeasuredPicture when somebody last looked.
    using Reference = std::map<std::string, double>;

    PaceCheck(id<MTLDevice> device, id<MTLLibrary> library, id<MTLLibrary> measured, NSURL* resources,
              client::RoutePicture::Size size);

    [[nodiscard]] static Reference read(const std::string& file);

    /// Prints a line for each view.
    [[nodiscard]] Verdict run(const Reference& reference);

private:
    [[nodiscard]] double time(const client::RouteStop& stop);
    [[nodiscard]] double time_measured() const;

    id<MTLCommandQueue> queue_;
    client::RoutePicture picture_;
    MeasuredPicture measured_;
};

}  // namespace vw::frame_times
