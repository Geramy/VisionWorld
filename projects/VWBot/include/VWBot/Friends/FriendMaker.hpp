#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Core/TickClock.hpp>
#include <VWShared/Friends/FriendRequest.hpp>
#include <VWShared/Friends/OwnFriends.hpp>

#include <chrono>
#include <map>
#include <utility>

namespace vw::bot {

/// Agrees when someone asks a bot to be friends, a while after they did, and lets them
/// come along.
class FriendMaker {
public:
    /// Without a while it never agrees.
    explicit FriendMaker(std::chrono::seconds after = {}) : after_(after) {}

    /// Call it after the client has received.
    template <typename Client>
    void run(Client& client, TimePoint now) {
        if (after_ == std::chrono::seconds{}) {
            return;
        }
        std::map<PersonId, TimePoint> still_waiting;
        for (const auto& one : client.known().friends.all().friends) {
            if (one.state != land::FriendState::TheyAsked) {
                continue;
            }
            const auto found = waiting_since_.find(one.person);
            auto since = found == waiting_since_.end() ? now : found->second;
            if (now - since >= after_) {
                client.ask_land(land::AskFriend{one.person});
                client.ask_land(land::OpenToFriend{one.person, land::Openness::Visits});
                // Once more later, should the server not have done it.
                since = now;
            }
            still_waiting.emplace(one.person, since);
        }
        waiting_since_ = std::move(still_waiting);
        // Nobody here reads the answers.
        static_cast<void>(client.known_land().take_answers());
    }

private:
    std::chrono::seconds after_;
    std::map<PersonId, TimePoint> waiting_since_;
};

}  // namespace vw::bot
