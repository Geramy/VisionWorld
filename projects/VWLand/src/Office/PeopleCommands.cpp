#include <VWLand/Office/PeopleCommands.hpp>

#include <VWLand/Office/ModelUse.hpp>

#include <utility>

namespace vw::land {

PeopleCommands::Result PeopleCommands::done(Outcome<PeopleChanges> outcome) const {
    if (!outcome) {
        return outcome.refusal();
    }
    LandChanges changes;
    changes.people = std::move(*outcome);
    const auto& groups = changes.people.groups;
    if (groups.empty()) {
        return changes;
    }
    const auto group = groups.gone.empty() ? groups.put.front().id : groups.gone.front();
    if (!groups.gone.empty() && !base_.books.land.owned_by(group).empty()) {
        return Refusal::StillOwnsLand;
    }
    return base_.logged(std::move(changes), Deed::GroupChanged, group);
}

PeopleCommands::Result PeopleCommands::befriend(PersonId other) const {
    return done(friends_.befriend(base_.by, other));
}

PeopleCommands::Result PeopleCommands::unfriend(PersonId other) const {
    return done(friends_.unfriend(base_.by, other));
}

PeopleCommands::Result PeopleCommands::block(PersonId other, const std::string& known_as) const {
    return done(friends_.block(base_.by, other, known_as));
}

PeopleCommands::Result PeopleCommands::unblock(PersonId other) const {
    return done(friends_.unblock(base_.by, other));
}

PeopleCommands::Result PeopleCommands::open_to(PersonId other,
                                               const std::optional<Openness>& openness) const {
    return done(friends_.open_to(base_.by, other, openness));
}

PeopleCommands::Result PeopleCommands::open_to_all(Openness openness) const {
    return done(friends_.open_to_all(base_.by, openness));
}

PeopleCommands::Result PeopleCommands::wear(const avatar::AvatarLook& look) const {
    // A world never names to others what it does not hold.
    if (const auto refusal =
            look.painted_skin() ? ModelUse{base_.books}.objection_to_skin(*look.painted_skin()) : std::nullopt) {
        return *refusal;
    }
    return done(looks_.wear(base_.by, look));
}

PeopleCommands::Result PeopleCommands::found_group(const std::string& name) const {
    return done(groups_.found(base_.by, name));
}

PeopleCommands::Result PeopleCommands::invite(GroupId group, PersonId person) const {
    return done(groups_.invite(base_.by, group, person));
}

PeopleCommands::Result PeopleCommands::join(GroupId group) const {
    return done(groups_.join(base_.by, group));
}

PeopleCommands::Result PeopleCommands::remove(GroupId group, PersonId person) const {
    return done(groups_.remove(base_.by, group, person));
}

PeopleCommands::Result PeopleCommands::dissolve(GroupId group) const {
    return done(groups_.dissolve(base_.by, group));
}

PeopleCommands::Result PeopleCommands::add_role(GroupId group, const Role& role) const {
    return done(groups_.add_role(base_.by, group, role));
}

PeopleCommands::Result PeopleCommands::change_role(GroupId group, RoleId id,
                                                   const Role& role) const {
    return done(groups_.change_role(base_.by, group, id, role));
}

PeopleCommands::Result PeopleCommands::remove_role(GroupId group, RoleId id) const {
    return done(groups_.remove_role(base_.by, group, id));
}

PeopleCommands::Result PeopleCommands::assign(GroupId group, PersonId person, RoleId role) const {
    return done(groups_.assign(base_.by, group, person, role));
}

}  // namespace vw::land
