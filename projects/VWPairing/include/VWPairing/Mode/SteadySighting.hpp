#pragma once

#include <VWPairing/Mode/Sighting.hpp>

namespace vw::pairing {

/// What is seen on the network without its short gaps. All times are in seconds.
class SteadySighting {
public:
    /// Wi-Fi comes back within this, or the glasses are gone.
    static constexpr double kLongestGap = 10.0;

    void see(Glasses glasses, double now);
    void advance(double now);

    [[nodiscard]] Glasses glasses() const { return steady_; }

private:
    Glasses seen_ = Glasses::None;
    Glasses steady_ = Glasses::None;
    double last_there_ = 0.0;
};

}  // namespace vw::pairing
