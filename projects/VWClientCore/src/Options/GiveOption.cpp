#include <VWClientCore/Options/GiveOption.hpp>

#include <algorithm>
#include <utility>
#include <variant>

namespace vw::client {
namespace {

const land::CityPlan::Owner* owner_of(const Target& target) {
    const auto& [facts, city] = *target.land;
    return city && city->is_claimed() ? city->owner_of(city->at(facts.tile)) : nullptr;
}

std::vector<Heir> without_owner(std::vector<Heir> heirs, const Target& target) {
    if (const auto* owner = owner_of(target)) {
        std::erase_if(heirs, [&](const Heir& heir) { return heir.who == owner->who; });
    }
    return heirs;
}

std::vector<Option> last_step(const land::LandOwner& to, const GiveOption::Request& request) {
    return {{.id = "keep",
             .name = "Keep it",
             .symbol = "arrow.uturn.backward",
             .act = [](const Target&) {}},
            {.id = "give-for-good",
             .name = "Give it to them",
             .symbol = "gift.fill",
             .act = [to, request](const Target& target) {
                 request(land::GiveArea{.area = *target.land->facts.area, .to = to});
             }}};
}

Option row_for(const Heir& heir, const GiveOption::Request& request) {
    const bool is_group = std::holds_alternative<GroupId>(heir.who);
    const auto number = std::visit([](auto id) { return static_cast<std::uint64_t>(id); }, heir.who);
    return {.id = (is_group ? "give-group-" : "give-person-") + std::to_string(number),
            .name = heir.name,
            .symbol = is_group ? "person.3.fill" : "person.fill",
            .steps = [to = heir.who, request](const Target&) { return last_step(to, request); },
            .note = "It will be theirs, and you cannot take it back."};
}

}  // namespace

std::vector<Heir> Heir::of(const FriendsView& view) {
    std::vector<Heir> heirs;
    const auto add_friends = [&](bool are_here) {
        for (const auto& one : view.friends.all().friends) {
            if (one.state == land::FriendState::Friends && !one.name.empty() &&
                view.friends.presence_of(one.person).is_online == are_here) {
                heirs.push_back({one.person, one.name});
            }
        }
    };
    add_friends(true);
    add_friends(false);
    for (const auto& group : view.groups) {
        if (!group.is_invitation) {
            heirs.push_back({group.group, group.name});
        }
    }
    return heirs;
}

Option GiveOption::make(Heirs heirs, Request request) {
    return {.id = "give",
            .name = "Give this land away",
            .symbol = "gift.fill",
            .place = OptionPlace::Owner,
            .applies =
                [heirs](const Target& target) {
                    return target.land && target.land->facts.area &&
                           target.land->facts.options.contains(land::LandOption::Give) &&
                           !without_owner(heirs(), target).empty();
                },
            .steps =
                [heirs, request = std::move(request)](const Target& target) {
                    std::vector<Option> rows;
                    for (const auto& heir : without_owner(heirs(), target)) {
                        rows.push_back(row_for(heir, request));
                    }
                    return rows;
                }};
}

}  // namespace vw::client
