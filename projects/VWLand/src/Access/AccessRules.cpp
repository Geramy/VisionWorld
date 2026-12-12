#include <VWLand/Access/AccessRules.hpp>

#include <array>
#include <utility>

namespace vw::land {
namespace {

constexpr ActionSet kOnlyFromTheOwner{Action::Manage, Action::Transfer};
constexpr std::array kGivableByManagers{Action::Enter, Action::Build, Action::Terraform,
                                        Action::MoveObjects, Action::Copy};

AccessRules::Result with(AccessList list) {
    if (list.size() > AccessList::kMaxEntries) {
        return Refusal::TooMany;
    }
    Changes<AccessList> changes;
    changes.put.push_back(std::move(list));
    return changes;
}

}  // namespace

Outcome<ActionSet> AccessRules::givable_by(PersonId by, AreaId id, Time now) const {
    const auto* area = land_.areas().find(id);
    if (area == nullptr) {
        return Refusal::NoSuchArea;
    }
    const auto manages = resolver_.explain_on(*area, by, Action::Manage, now);
    if (!manages) {
        return Refusal::NotYours;
    }
    if (manages.reason == Reason::Owner) {
        return ActionSet::all();
    }
    ActionSet held;
    for (const auto action : kGivableByManagers) {
        if (resolver_.explain_on(*area, by, action, now)) {
            held = ActionSet::from_bits(held.bits() | ActionSet{action}.bits());
        }
    }
    return held;
}

std::optional<Refusal> AccessRules::missing(const Subject& subject) const {
    if (const auto* person = std::get_if<PersonId>(&subject)) {
        return people_.exists(*person) ? std::nullopt : std::optional{Refusal::NoSuchPerson};
    }
    if (const auto* members = std::get_if<GroupMembers>(&subject)) {
        const auto* group = people_.groups().find(members->group);
        if (group == nullptr) {
            return Refusal::NoSuchGroup;
        }
        return members->role && !group->roles.contains(*members->role)
                   ? std::optional{Refusal::NoSuchRole}
                   : std::nullopt;
    }
    if (const auto* neighbours = std::get_if<Neighbours>(&subject)) {
        return land_.cities().contains(neighbours->region) ||
                       regions_.regions().contains(neighbours->region)
                   ? std::nullopt
                   : std::optional{Refusal::NoSuchArea};
    }
    return std::nullopt;
}

AccessList AccessRules::editable(AreaId area, Time now) const {
    auto list = access_.of(area).without_ended(now);
    list.area = area;
    return list;
}

AccessRules::Result AccessRules::give(PersonId by, AreaId area, const Subject& to,
                                      const Grant& grant, Time now) const {
    const auto givable = givable_by(by, area, now);
    if (!givable) {
        return givable.refusal();
    }
    auto list = editable(area, now);
    const auto held = list.grants.find(to);
    const auto before = held == list.grants.end() ? ActionSet{} : held->second.actions;
    const auto is_raising_themselves = *givable != ActionSet::all() && to == Subject{by};
    if (is_raising_themselves || !givable->includes(grant.actions) || !givable->includes(before)) {
        return Refusal::RightNotHeld;
    }
    if (grant.actions.empty()) {
        list.grants.erase(to);
        return with(std::move(list));
    }
    if (const auto refusal = missing(to)) {
        return *refusal;
    }
    if (std::holds_alternative<Everyone>(to) && !(grant.actions & kOnlyFromTheOwner).empty()) {
        return Refusal::TooWide;
    }
    list.grants.insert_or_assign(to, grant);
    return with(std::move(list));
}

AccessRules::Result AccessRules::ban(PersonId by, AreaId area, PersonId person, const Term& term,
                                     Time now) const {
    const auto givable = givable_by(by, area, now);
    if (!givable) {
        return givable.refusal();
    }
    if (!people_.exists(person)) {
        return Refusal::NoSuchPerson;
    }
    const auto& land = *land_.areas().find(area);
    const auto manages = resolver_.explain_on(land, person, Action::Manage, now);
    const auto by_owner = people_.speaks_for(by, *land.owner);
    if (manages && (manages.reason == Reason::Owner || !by_owner)) {
        return Refusal::RunsTheLand;
    }
    auto list = editable(area, now);
    list.bans.insert_or_assign(person, term);
    return with(std::move(list));
}

AccessRules::Result AccessRules::unban(PersonId by, AreaId area, PersonId person, Time now) const {
    const auto givable = givable_by(by, area, now);
    if (!givable) {
        return givable.refusal();
    }
    auto list = editable(area, now);
    if (list.bans.erase(person) == 0) {
        return Refusal::NotMember;
    }
    return with(std::move(list));
}

}  // namespace vw::land
