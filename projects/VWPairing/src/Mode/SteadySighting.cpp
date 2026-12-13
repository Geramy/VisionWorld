#include <VWPairing/Mode/SteadySighting.hpp>

namespace vw::pairing {

void SteadySighting::see(Glasses glasses, double now) {
    advance(now);
    seen_ = glasses;
    advance(now);
}

void SteadySighting::advance(double now) {
    // The own glasses count for longer than others that come into sight in their gap.
    if (seen_ >= steady_) {
        steady_ = seen_;
        last_there_ = now;
    } else if (now - last_there_ > kLongestGap) {
        steady_ = seen_;
    }
}

}  // namespace vw::pairing
