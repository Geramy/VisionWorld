#include <VWServer/App/TickClock.hpp>

namespace vw::server {

TickClock::TickClock(std::uint16_t rate_hz, TimePoint start)
    : step_(Duration{std::chrono::seconds{1}} / rate_hz), next_(start + step_) {}

std::uint32_t TickClock::take_due_steps(TimePoint now) {
    if (now < next_) {
        return 0;
    }

    const auto due = (now - next_) / step_ + 1;
    if (due > kMaxStepsAtOnce) {
        next_ = now + step_;
        return kMaxStepsAtOnce;
    }
    next_ += due * step_;
    return static_cast<std::uint32_t>(due);
}

}  // namespace vw::server
