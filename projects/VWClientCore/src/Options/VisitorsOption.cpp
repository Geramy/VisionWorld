#include <VWClientCore/Options/VisitorsOption.hpp>

#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace vw::client {
namespace {

RightsLink::Place place_of(const Target& target) {
    const auto& [facts, city] = *target.land;
    const auto* owner = target.land->owner();
    return {.area = *facts.area,
            .city = city ? city->name : std::string{},
            .is_of_group = owner != nullptr && std::holds_alternative<GroupId>(owner->who),
            // Only the owner can give land away.
            .is_own = facts.options.contains(land::LandOption::Give)};
}

Option let_in(const std::shared_ptr<RightsLink>& rights, Visitors who, std::string id,
              std::string name, std::string symbol) {
    return {.id = std::move(id),
            .name = std::move(name),
            .symbol = std::move(symbol),
            .act = [rights, who](const Target& target) {
                rights->let_in({*target.land->facts.area, who});
            }};
}

}  // namespace

Option VisitorsOption::make(std::shared_ptr<RightsLink> rights, std::function<void()> open_page) {
    return {.id = "visitors",
            .name = "Who may come here",
            .symbol = "person.badge.key.fill",
            .place = OptionPlace::Owner,
            .applies =
                [](const Target& target) {
                    // Everyone may always walk on a road.
                    return target.land && target.land->facts.area &&
                           target.land->facts.state != land::LandState::Road &&
                           target.land->facts.options.contains(land::LandOption::ManageRights);
                },
            .steps =
                [rights = std::move(rights),
                 open_page = std::move(open_page)](const Target& target) {
                    std::vector<Option> rows{let_in(rights, Visitors::Everyone, "let-everyone",
                                                    "Everyone", "person.3.fill")};
                    if (const auto place = place_of(target); !place.is_of_group) {
                        rows.push_back(let_in(
                            rights, Visitors::Friends, "let-friends",
                            place.is_own ? "Only my friends" : "Only friends of the owner",
                            "person.2.fill"));
                    }
                    rows.push_back(let_in(rights, Visitors::Nobody, "let-nobody", "Nobody else",
                                          "lock.fill"));
                    rows.push_back({.id = "rights",
                                    .name = "Choose people",
                                    .symbol = "person.crop.circle.badge.checkmark",
                                    .act = [rights, open_page](const Target& chosen) {
                                        rights->look_at(place_of(chosen));
                                        open_page();
                                    }});
                    return rows;
                }};
}

}  // namespace vw::client
