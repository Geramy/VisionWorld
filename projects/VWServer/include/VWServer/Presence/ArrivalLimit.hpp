#pragma once

#include <VWServer/World/WorldRules.hpp>
#include <VWShared/Core/TickClock.hpp>

#include <map>
#include <string>

namespace vw::server {

/// Keeps one device from entering the world over and over.
class ArrivalLimit {
public:
    explicit ArrivalLimit(const WorldRules& rules)
        : max_wait_(rules.time_per_arrival * 2 * rules.connections_per_device),
          time_each_(rules.time_per_arrival) {}

    /// Counts an arrival from `origin`. False when there were too many lately.
    [[nodiscard]] bool allows(const std::string& origin, TimePoint now);

private:
    /// Forgets the origins that have not arrived for a long time.
    void forget_the_rested(TimePoint now);

    Duration max_wait_;
    Duration time_each_;
    /// When each origin will have all its arrivals back.
    std::map<std::string, TimePoint> rested_at_;
};

}  // namespace vw::server
