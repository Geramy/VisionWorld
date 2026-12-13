#pragma once

#include <VWBot/Story/Storyteller.hpp>
#include <VWShared/Friends/FriendRequest.hpp>

#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace vw::bot {

/// Ann has the world forget her. Both must have entered it.
template <typename Transport>
class RemovalStory {
public:
    using Client = client::WorldClient<Transport>;

    RemovalStory(Client& ann, Client& bob, typename Storyteller<Transport>::LetTimePass let_time_pass)
        : ann_(ann), bob_(bob), story_(std::move(let_time_pass)) {}

    /// With Bob as heir of her land they have to be friends. Returns what went wrong.
    [[nodiscard]] std::vector<std::string> remove(bool is_bob_heir) {
        const auto bob = story_.person_of(bob_);
        story_.ask(ann_, land::RemoveMe{is_bob_heir ? std::optional{bob} : std::nullopt},
                   "being removed");
        story_.expect("Bob knows nobody any more", [&] {
            const auto& known = bob_.known().friends.all();
            return known.friends.empty() && known.blocked.empty();
        });
        return story_.take_problems();
    }

    /// Once the server has started again or Ann has come back.
    [[nodiscard]] std::vector<std::string> verify() {
        story_.expect("Ann is someone new", [&] { return story_.person_of(ann_) != PersonId{}; });
        const auto& friends = ann_.known().friends.all();
        const auto& own_land = ann_.known_land().own_land();
        if (!friends.friends.empty() || !friends.blocked.empty() ||
            (own_land && !own_land->empty()) || !ann_.known_land().groups().empty()) {
            story_.complain("something of Ann is still there");
        }
        return story_.take_problems();
    }

private:
    Client& ann_;
    Client& bob_;
    Storyteller<Transport> story_;
};

}  // namespace vw::bot
