#pragma once

#include <VWClientCore/Timing/ArrivalTally.hpp>

#include <cstdint>

namespace vw::client {

/// Writes into startup.log how evenly the news of the others arrived: after 20 seconds,
/// then every minute, and at the end of the visit.
class ArrivalLog {
public:
    ArrivalLog() = default;
    ArrivalLog(const ArrivalLog&) = delete;
    ArrivalLog& operator=(const ArrivalLog&) = delete;
    ~ArrivalLog();

    void add(std::uint32_t tick, std::uint16_t tick_rate_hz, double seconds);

private:
    void write();

    ArrivalTally tally_;
    bool is_first_ = true;
};

}  // namespace vw::client
