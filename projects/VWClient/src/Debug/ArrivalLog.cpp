#include <VWClient/Debug/ArrivalLog.hpp>

#include <VWClient/Debug/StartupLog.hpp>

#include <format>
#include <utility>

namespace vw::client {

ArrivalLog::~ArrivalLog() {
    if (tally_.count() > 0) {
        write();
    }
}

void ArrivalLog::add(const AvatarSnapshot& news, double seconds) {
    tally_.add(news.server_tick, news.tick_rate_hz, seconds, news.sightings);
    if (tally_.lasted() >= (is_first_ ? 20.0 : 60.0)) {
        write();
        is_first_ = false;
        tally_ = {};
        tally_.add(news.server_tick, news.tick_rate_hz, seconds, news.sightings);
    }
}

void ArrivalLog::write() {
    StartupLog::write(std::format("Last {:.0f} seconds: {}, {} steps back shown", tally_.lasted(), tally_.summary(),
                                  std::exchange(steps_back_, 0)));
}

}  // namespace vw::client
