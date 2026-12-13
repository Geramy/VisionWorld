#include <VWClientCore/Options/ThingOwnerOptions.hpp>

#include <string>

namespace vw::client {
namespace {

bool is_of_somebody_else(const FriendsView& view, const Target& target) {
    return !view.is_guest && !target.is_own_thing && target.owner != PersonId{};
}

}  // namespace

void ThingOwnerOptions::add(OptionList& options, const std::shared_ptr<FriendDeeds>& deeds,
                            const std::function<void(const Target&)>& report) {
    options.add(Ability::Thing, {.id = "thing-report",
                                 .name = "Report",
                                 .symbol = "exclamationmark.bubble.fill",
                                 .place = OptionPlace::Last,
                                 .applies =
                                     [deeds](const Target& target) {
                                         return is_of_somebody_else(*deeds->view(), target);
                                     },
                                 .act = report});
    options.add(Ability::Thing,
                {.id = "thing-block",
                 .name_for =
                     [](const Target& target) {
                         return target.owner_name.empty() ? std::string{"Block the owner"}
                                                          : "Block " + target.owner_name;
                     },
                 .symbol = "hand.raised.fill",
                 .place = OptionPlace::Last,
                 .applies =
                     [deeds](const Target& target) {
                         const auto view = deeds->view();
                         return is_of_somebody_else(*view, target) &&
                                view->friends.can_be_blocked(target.owner);
                     },
                 .act =
                     [deeds](const Target& target) {
                         deeds->wish(land::BlockPerson{target.owner, target.owner_name});
                     }});
}

}  // namespace vw::client
