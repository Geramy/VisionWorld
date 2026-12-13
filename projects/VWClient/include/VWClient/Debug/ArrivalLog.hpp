#pragma once

#include <VWClientCore/Timing/ArrivalTally.hpp>
#include <VWClientCore/World/AvatarSnapshot.hpp>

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

    void add(const AvatarSnapshot& news, double seconds);
    /// Somebody was shown going against their way so many times more.
    void add_steps_back(std::uint32_t count) { steps_back_ += count; }

private:
    void write();

    ArrivalTally tally_;
    std::uint32_t steps_back_ = 0;
    bool is_first_ = true;
};

}  // namespace vw::client
