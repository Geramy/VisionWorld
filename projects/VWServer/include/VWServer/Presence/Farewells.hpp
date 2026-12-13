#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Core/TickClock.hpp>

#include <chrono>
#include <map>
#include <vector>

namespace vw::server {

/// Connections whose visit is over, but which have yet to hear why. Closing them at once
/// could take the last packet with it.
class Farewells {
public:
    void put(PeerId peer, TimePoint now) { ends_at_.emplace(peer, now + kTimeToRead); }
    void left(PeerId peer) { ends_at_.erase(peer); }

    /// Whoever is here may not begin another visit.
    [[nodiscard]] bool contains(PeerId peer) const { return ends_at_.contains(peer); }

    /// Those that have to go now.
    [[nodiscard]] std::vector<PeerId> due(TimePoint now) const {
        std::vector<PeerId> due;
        for (const auto& [peer, end] : ends_at_) {
            if (now >= end) {
                due.push_back(peer);
            }
        }
        return due;
    }

private:
    static constexpr std::chrono::seconds kTimeToRead{2};

    std::map<PeerId, TimePoint> ends_at_;
};

}  // namespace vw::server
