#pragma once

#include <VWClientCore/Friends/FriendsLink.hpp>
#include <VWClientCore/World/WorldClient.hpp>

#include <cstdint>
#include <memory>
#include <optional>
#include <set>
#include <variant>
#include <vector>

namespace vw::client {

/// The network thread's end of a `FriendsLink`, for one visit.
class FriendsErrand {
public:
    /// `link` must outlive this. What was wanted while there was no connection would come
    /// as a surprise now, so it is forgotten.
    explicit FriendsErrand(FriendsLink& link) : link_(link) {
        show({});
        static_cast<void>(link_.take_wishes());
    }

    /// Call it after the client has received.
    template <typename Transport>
    void run(WorldClient<Transport>& client) {
        if (!client.is_joined()) {
            return;
        }
        for (const auto& deed : link_.take_wishes()) {
            const auto request =
                std::visit([&](const auto& one) { return client.ask(one); }, deed);
            asked_.insert(request);
            const auto* about_player = std::get_if<land::FriendRequest>(&deed);
            if (about_player && std::holds_alternative<land::RemoveMe>(*about_player)) {
                removal_ = request;
            }
        }
        for (const auto& answer : client.known().land.take_answers_to(asked_)) {
            hear(answer);
        }
        const auto& friends = client.known().friends;
        const auto& people = client.known_land().people();
        const auto& groups = client.known_land().groups();
        if (friends.change_count() != shown_changes_ || people != shown_people_ ||
            groups != shown_groups_) {
            shown_changes_ = friends.change_count();
            shown_people_ = people;
            shown_groups_ = groups;
            const auto own = client.known_land().person_of(client.player());
            show({.friends = friends,
                  .people = people,
                  .groups = groups,
                  .own = own.value_or(PersonId{}),
                  .is_guest = !own});
        }
    }

private:
    void hear(const packets::VWLandAnswerPacket& answer) {
        asked_.erase(answer.request());
        if (answer.refusal()) {
            link_.refuse(*answer.refusal());
        } else if (removal_ == answer.request()) {
            link_.note(Removal::Underway);
        }
    }

    void show(FriendsView view) {
        std::erase_if(view.people, [](const auto& one) { return one.second == PersonId{}; });
        link_.show(std::make_shared<const FriendsView>(std::move(view)));
    }

    FriendsLink& link_;
    std::set<std::uint32_t> asked_;
    std::optional<std::uint32_t> removal_;
    std::uint64_t shown_changes_ = 0;
    std::map<PlayerId, PersonId> shown_people_;
    std::vector<land::OwnGroup> shown_groups_;
};

}  // namespace vw::client
