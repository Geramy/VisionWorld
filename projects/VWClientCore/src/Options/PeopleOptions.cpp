#include <VWClientCore/Options/PeopleOptions.hpp>

#include <functional>
#include <string>
#include <utility>

namespace vw::client {
namespace {

using Applies = std::function<bool(const FriendsView&, PlayerId)>;
using Act = std::function<void(PersonId, const Target&)>;

class PeopleOptionMaker {
public:
    PeopleOptionMaker(OptionList& options, std::shared_ptr<FriendDeeds> deeds)
        : options_(options), deeds_(std::move(deeds)) {}

    void add(std::string id, std::string name, std::string symbol, const Applies& applies,
             const Act& act) const {
        const auto can_do = [applies](const FriendsView& view, PlayerId player) {
            return !view.is_guest && view.person_of(player) && applies(view, player);
        };
        options_.add(Ability::Person,
                     {.id = std::move(id),
                      .name = std::move(name),
                      .symbol = std::move(symbol),
                      .applies =
                          [deeds = deeds_, can_do](const Target& target) {
                              return can_do(*deeds->view(), target.player);
                          },
                      .act =
                          [deeds = deeds_, can_do, act](const Target& target) {
                              // They may have agreed while the options were open.
                              const auto view = deeds->view();
                              if (can_do(*view, target.player)) {
                                  act(*view->person_of(target.player), target);
                              }
                          }});
    }

private:
    OptionList& options_;
    std::shared_ptr<FriendDeeds> deeds_;
};

Applies when(land::FriendState state) {
    return [state](const FriendsView& view, PlayerId player) {
        return view.state_of(player) == state;
    };
}

bool is_stranger(const FriendsView& view, PlayerId player) {
    return !view.state_of(player) && !view.has_blocked(player);
}

/// A slip of the hand must not end a friendship, so friends are blocked on the page, which
/// asks first.
bool can_be_blocked(const FriendsView& view, PlayerId player) {
    return !view.has_blocked(player) && view.state_of(player) != land::FriendState::Friends;
}

}  // namespace

void PeopleOptions::add(OptionList& options, const std::shared_ptr<FriendDeeds>& deeds,
                        const Pages& pages) {
    const PeopleOptionMaker people{options, deeds};
    const auto ask = [deeds](PersonId person, const Target&) {
        deeds->wish(land::AskFriend{person});
    };
    people.add("write", "Write", "bubble.left.fill", when(land::FriendState::Friends),
               [write = pages.write](PersonId person, const Target&) { write(person); });
    people.add("agree-friend", "Agree to be friends", "person.fill.checkmark",
               when(land::FriendState::TheyAsked), ask);
    people.add("ask-friend", "Ask to be friends", "person.fill.badge.plus", is_stranger, ask);
    people.add("block", "Block", "hand.raised.fill", can_be_blocked,
               [deeds](PersonId person, const Target& target) {
                   deeds->wish(land::BlockPerson{person, target.name});
               });
    people.add("unblock", "Unblock", "hand.raised.slash.fill",
               [](const FriendsView& view, PlayerId player) { return view.has_blocked(player); },
               [deeds](PersonId person, const Target&) {
                   deeds->wish(land::UnblockPerson{person});
               });
    people.add("report", "Report", "exclamationmark.bubble.fill",
               [](const FriendsView&, PlayerId) { return true; },
               [report = pages.report](PersonId person, const Target& target) {
                   report(person, target.name);
               });
}

}  // namespace vw::client
