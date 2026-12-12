#pragma once

#include <VWBot/Story/Storyteller.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Friends/FriendRequest.hpp>
#include <VWShared/Land/CityPlace.hpp>

#include <array>
#include <chrono>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace vw::bot {

/// How Ann and Bob become friends, and later how Ann has enough of Bob. Both must have
/// entered the world and stand where they arrived.
template <typename Transport>
class FriendStory {
public:
    using Client = client::WorldClient<Transport>;

    FriendStory(Client& ann, Client& bob, typename Storyteller<Transport>::LetTimePass let_time_pass)
        : ann_(ann), bob_(bob), story_(std::move(let_time_pass)) {}

    /// They become friends, and Bob lets Ann come to them. Returns what went wrong.
    [[nodiscard]] std::vector<std::string> build() {
        story_.ask(ann_, land::AskFriend{bob()}, "asking Bob");
        story_.expect("Bob has a request",
                      [&] { return bob_.known().friends.request_count() == 1; });
        story_.ask(bob_, land::AskFriend{ann()}, "agreeing");
        story_.ask(bob_, land::OpenToFriend{ann(), land::Openness::Visits}, "letting Ann come");
        return story_.take_problems();
    }

    /// Returns what is not as `build` left it. It changes nothing but where Bob stands.
    [[nodiscard]] std::vector<std::string> verify() {
        story_.expect("both know that they are friends", [&] {
            return ann_.known().friends.state_of(bob()) == land::FriendState::Friends &&
                   bob_.known().friends.state_of(ann()) == land::FriendState::Friends;
        });
        story_.expect("Ann sees that Bob is here and may come", [&] {
            const auto presence = ann_.known().friends.presence_of(bob());
            return presence.is_online && presence.city && presence.player == bob_.player();
        });
        story_.expect("Bob does not see where Ann is", [&] {
            const auto presence = bob_.known().friends.presence_of(ann());
            return presence.is_online && !presence.city && !presence.player;
        });
        go_far(bob_);
        story_.expect("Ann sees which city Bob went to", [&] {
            return ann_.known().friends.presence_of(bob()).city ==
                   land::CityPlace::containing(bob_.own()->position());
        });
        if (travel(ann_, bob_.player()) != packets::TravelResult::Granted) {
            story_.complain("Ann may not come to Bob");
        } else if (length(offset_between(ann_.own()->position(), bob_.own()->position())) > 15.0F) {
            story_.complain("Ann did not arrive beside Bob");
        }
        return story_.take_problems();
    }

    /// Ann blocks Bob, who learns no more than that they are no friends.
    [[nodiscard]] std::vector<std::string> part() {
        story_.ask(ann_, land::BlockPerson{bob(), "Bob"}, "blocking Bob");
        story_.ask(bob_, land::AskFriend{ann()}, "asking Ann again");
        return story_.take_problems();
    }

    /// Returns what is not as `part` left it.
    [[nodiscard]] std::vector<std::string> verify_parted() {
        story_.expect("Ann has blocked Bob", [&] {
            return ann_.known().friends.has_blocked(bob()) &&
                   !ann_.known().friends.state_of(bob());
        });
        story_.expect("Bob waits for an answer", [&] {
            return bob_.known().friends.state_of(ann()) == land::FriendState::YouAsked &&
                   bob_.known().friends.all().blocked.empty();
        });
        return story_.take_problems();
    }

private:
    [[nodiscard]] PersonId ann() const { return Storyteller<Transport>::person_of(ann_); }
    [[nodiscard]] PersonId bob() const { return Storyteller<Transport>::person_of(bob_); }

    /// Empty when the server says nothing.
    template <typename Goal>
    std::optional<packets::TravelResult> travel(Client& who, const Goal& goal) {
        who.travel_to(goal);
        std::optional<packets::VWTravelAnswerPacket> answer;
        story_.expect("travelling is answered", [&] {
            answer = who.take_travel_answer();
            return answer.has_value();
        });
        return answer ? std::optional{answer->result()} : std::nullopt;
    }

    /// Some of these are sea or too steep, depending on the land. The first is flat.
    void go_far(Client& who) {
        constexpr std::array<land::CityPlace, 6> kCities{
            {{-1, 2}, {0, 2}, {2, 0}, {2, -1}, {0, -2}, {-2, 0}}};
        for (const auto& city : kCities) {
            const auto result =
                travel(who, wire::WorldPosition{city.x, city.z, wire::Vec3{512, 0, 512}});
            if (result == packets::TravelResult::Granted) {
                return;
            }
            // The server takes no other wish for half a second.
            for (auto waited = std::chrono::milliseconds{}; waited < std::chrono::seconds{1};) {
                waited += story_.let_time_pass();
            }
        }
        story_.complain("there is nowhere to stand");
    }

    Client& ann_;
    Client& bob_;
    Storyteller<Transport> story_;
};

}  // namespace vw::bot
