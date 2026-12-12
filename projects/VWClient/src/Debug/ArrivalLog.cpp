#include <VWClient/Debug/ArrivalLog.hpp>

#include <VWClient/Debug/StartupLog.hpp>

#include <format>

namespace vw::client {

ArrivalLog::~ArrivalLog() {
    if (tally_.count() > 0) {
        write();
    }
}

void ArrivalLog::add(std::uint32_t tick, std::uint16_t tick_rate_hz, double seconds) {
    tally_.add(tick, tick_rate_hz, seconds);
    if (tally_.lasted() >= (is_first_ ? 20.0 : 60.0)) {
        write();
        is_first_ = false;
        tally_ = {};
        tally_.add(tick, tick_rate_hz, seconds);
    }
}

void ArrivalLog::write() {
    StartupLog::write(std::format("Last {:.0f} seconds: {}", tally_.lasted(), tally_.summary()));
}

}  // namespace vw::client
