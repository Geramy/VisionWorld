#include <VWLand/Access/PermissionResolver.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <cmath>

namespace vw::land {
namespace {

Reason reason_for(const Subject& subject) {
    struct Visitor {
        Reason operator()(PersonId) const { return Reason::GivenToPerson; }
        Reason operator()(const GroupMembers&) const { return Reason::GivenToGroup; }
        Reason operator()(const OwnersFriends&) const { return Reason::GivenToFriends; }
        Reason operator()(const Neighbours&) const { return Reason::GivenToNeighbours; }
        Reason operator()(const Everyone&) const { return Reason::GivenToEveryone; }
    };
    return std::visit(Visitor{}, subject);
}

}  // namespace

Answer PermissionResolver::explain(const Request& request) const {
    if (const auto reason = stopped_before(request)) {
        return {false, *reason, {}};
    }
    return explain_at(land_.area_at(request.where), request);
}

Answer PermissionResolver::explain(const Request& request, float half_x, float half_z) const {
    if (const auto reason = stopped_before(request)) {
        return {false, *reason, {}};
    }
    const auto box = GroundBox::around(request.where, half_x, half_z);
    if (!box) {
        return {false, Reason::NoSuchPlace, {}};
    }
    const auto under = land_.under(*box);
    for (const auto* area : under.areas) {
        if (const auto answer = explain_at(area, request); !answer) {
            return answer;
        }
    }
    if (under.has_unclaimed) {
        if (const auto answer = explain_at(nullptr, request); !answer) {
            return answer;
        }
    }
    return explain_at(land_.area_at(request.where), request);
}

std::optional<Reason> PermissionResolver::stopped_before(const Request& request) const {
    if (!is_valid(request.where) || !std::isfinite(request.above_ground_metres)) {
        return Reason::NoSuchPlace;
    }
    return stopped(request.person, request.action, request.now);
}

std::optional<Reason> PermissionResolver::stopped(PersonId id, Action action, Time now) const {
    const auto* person = people_.people().find(id);
    if (person == nullptr) {
        return action == Action::Enter ? std::nullopt : std::optional{Reason::NoSuchPerson};
    }
    return person->is_suspended(now) ? std::optional{Reason::Suspended} : std::nullopt;
}

Answer PermissionResolver::explain_at(const LandArea* area, const Request& request) const {
    if (area == nullptr) {
        return {request.action == Action::Enter, Reason::Unclaimed, {}};
    }
    const auto& limits = land_.cities().find(area->city)->limits;
    if (request.action == Action::Enter &&
        request.above_ground_metres > limits.highest_build_metres) {
        return {true, Reason::OpenSky, area->id};
    }
    const auto answer = explain_on(*area, request.person, request.action, request.now);
    if (answer && !is_within_limits(*area, request)) {
        return {false, Reason::BeyondCityLimits, area->id};
    }
    return answer;
}

bool PermissionResolver::is_within_limits(const LandArea& area, const Request& request) const {
    const auto& limits = land_.cities().find(area.city)->limits;
    switch (request.action) {
        case Action::Build:
        case Action::MoveObjects:
        case Action::Copy:
            return request.above_ground_metres <= limits.highest_build_metres;
        case Action::Terraform:
            return height_of(request.where) >= limits.lowest_ground_metres &&
                   height_of(request.where) <= limits.highest_ground_metres;
        case Action::Enter:
        case Action::Transfer:
        case Action::Manage:
            return true;
    }
    return false;
}

Answer PermissionResolver::explain_on(const LandArea& area, PersonId person, Action action,
                                      Time now) const {
    const auto allow = [&](Reason reason) { return Answer{true, reason, area.id}; };
    const auto refuse = [&](Reason reason) { return Answer{false, reason, area.id}; };

    if (const auto reason = stopped(person, action, now)) {
        return refuse(*reason);
    }
    if (area.is_road && action == Action::Enter) {
        return allow(Reason::PublicRoad);
    }
    const auto has_owner = area.owner && people_.exists(*area.owner);
    if (has_owner && people_.speaks_for(person, *area.owner)) {
        return allow(Reason::Owner);
    }
    if (access_.of(area.city).bans_at(person, now)) {
        return refuse(Reason::BannedFromCity);
    }
    if (access_.of(area.id).bans_at(person, now)) {
        return refuse(Reason::BannedFromArea);
    }
    if (!has_owner && action != Action::Enter) {
        return refuse(Reason::OwnerGone);
    }
    const auto reason = given(area, person, action, now);
    return reason ? allow(*reason) : refuse(Reason::NotGiven);
}

std::optional<Reason> PermissionResolver::given(const LandArea& area, PersonId person,
                                                Action action, Time now) const {
    const auto& grants = access_.of(area.id).grants;
    const auto own = grants.find(Subject{person});
    if (own != grants.end() && own->second.covers(action, now)) {
        return Reason::GivenToPerson;
    }
    if (const auto* owner = area.owner ? std::get_if<GroupId>(&*area.owner) : nullptr) {
        const auto* group = people_.groups().find(*owner);
        const auto* role = group == nullptr ? nullptr : group->role_of(person);
        if (role != nullptr && role->on_group_land.contains(action)) {
            return Reason::GroupRole;
        }
    }
    const auto found = std::find_if(
        grants.lower_bound(Subject{GroupMembers{}}), grants.end(), [&](const auto& entry) {
            return entry.second.covers(action, now) && is_in(entry.first, area, person);
        });
    return found == grants.end() ? std::nullopt : std::optional{reason_for(found->first)};
}

bool PermissionResolver::is_in(const Subject& subject, const LandArea& area, PersonId person) const {
    if (const auto* members = std::get_if<GroupMembers>(&subject)) {
        const auto* group = people_.groups().find(members->group);
        return group != nullptr && (members->role ? group->has_in_role(person, *members->role)
                                                  : group->members.contains(person));
    }
    if (std::holds_alternative<OwnersFriends>(subject)) {
        const auto* owner = area.owner ? std::get_if<PersonId>(&*area.owner) : nullptr;
        return owner != nullptr && people_.are_friends(person, *owner);
    }
    if (const auto* neighbours = std::get_if<Neighbours>(&subject)) {
        return owns_land_in(neighbours->region, person);
    }
    return std::holds_alternative<Everyone>(subject) || subject == Subject{person};
}

bool PermissionResolver::owns_land_in(AreaId region, PersonId person) const {
    return std::ranges::any_of(land_.owned_by(person), [&](AreaId id) {
        return regions_.is_within(land_.areas().find(id)->city, region);
    });
}

}  // namespace vw::land
