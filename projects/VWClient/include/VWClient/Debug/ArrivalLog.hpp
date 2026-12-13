#pragma once

#include <VWClientCore/Timing/ArrivalTally.hpp>
#include <VWClientCore/World/AvatarSnapshot.hpp>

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

private:
    void write();

    ArrivalTally tally_;
    bool is_first_ = true;
};

}  // namespace vw::client
