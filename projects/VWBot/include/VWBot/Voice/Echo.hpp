#pragma once

#include <VWClientCore/Neighbours/NeighbourErrand.hpp>
#include <VWShared/Core/TickClock.hpp>

#include <chrono>
#include <deque>
#include <utility>

namespace vw::bot {

/// Sends everybody near what they said and how they moved a moment later, so that one
/// person alone can try out both. Nothing is kept for longer.
class Echo {
public:
    /// Without a time it stays silent.
    explicit Echo(std::chrono::seconds after = {}) : after_(after) {}

    template <typename Transport>
    void run(client::WorldClient<Transport>& client, TimePoint now) {
        if (after_ == std::chrono::seconds{}) {
            return;
        }
        link_.is_microphone_on = true;
        errand_.run(client);
        while (auto frame = link_.from_neighbours.take()) {
            heard_.emplace_back(now + after_, *std::move(frame));
        }
        while (!heard_.empty() && heard_.front().first <= now) {
            static_cast<void>(link_.to_neighbours.post(std::move(heard_.front().second)));
            heard_.pop_front();
        }
    }

private:
    std::chrono::seconds after_;
    client::NeighbourLink link_;
    client::ChatLink chat_;
    client::NeighbourErrand errand_{link_, chat_};
    std::deque<std::pair<TimePoint, client::NeighbourLink::Frame>> heard_;
};

}  // namespace vw::bot
