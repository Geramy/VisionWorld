#include <VWLand/Regions/RegionRules.hpp>

#include <VWLand/Core/Name.hpp>

#include <algorithm>

namespace vw::land {

std::optional<LandOwner> RegionRules::speaker_for(AreaId area) const {
    if (const auto* region = regions_.regions().find(area)) {
        return speaker_for(region->leader());
    }
    const auto* city = land_.areas().find(area);
    return city != nullptr && city->is_city() ? city->owner : std::nullopt;
}

std::optional<RegionKind> RegionRules::kind_around(AreaId member) const {
    if (land_.cities().contains(member)) {
        return RegionKind::State;
    }
    const auto* region = regions_.regions().find(member);
    return region != nullptr && region->kind == RegionKind::State
               ? std::optional{RegionKind::Country}
               : std::nullopt;
}

std::optional<Refusal> RegionRules::refusal_to_join(AreaId member, RegionKind kind) const {
    if (!land_.areas().contains(member) && !regions_.regions().contains(member)) {
        return Refusal::NoSuchArea;
    }
    return kind_around(member) == kind ? std::nullopt : std::optional{Refusal::WrongKind};
}

Changes<Region> RegionRules::without(AreaId member) const {
    Changes<Region> changes;
    const auto* region = regions_.region_of(member);
    if (region == nullptr) {
        return changes;
    }
    if (region->members.size() > 1) {
        changes.put.push_back(*region);
        std::erase(changes.put.back().members, member);
    } else {
        changes = remove(region->id);
        changes.gone.push_back(region->id);
    }
    return changes;
}

Changes<Region> RegionRules::remove(AreaId member) const {
    auto changes = without(member);
    regions_.regions().for_each([&](const Region& region) {
        if (region.has_invited(member) && !changes.names(region.id)) {
            changes.put.push_back(region);
        }
    });
    for (auto& region : changes.put) {
        std::erase(region.invited, member);
    }
    return changes;
}

Outcome<Changes<Region>> RegionRules::found(const LandOwner& by, AreaId member,
                                            const std::string& name) const {
    const auto kind = kind_around(member);
    if (!kind) {
        return land_.areas().contains(member) || regions_.regions().contains(member)
                   ? Refusal::WrongKind
                   : Refusal::NoSuchArea;
    }
    if (speaker_for(member) != by) {
        return Refusal::NotYours;
    }
    if (!is_name(name)) {
        return Refusal::BadName;
    }
    if (regions_.region_of(member) != nullptr) {
        return Refusal::AlreadyMember;
    }
    Changes<Region> changes;
    changes.put.push_back(
        {.id = ids_.take<AreaId>(), .kind = *kind, .name = name, .members = {member}, .invited = {}});
    return changes;
}

Outcome<Changes<Region>> RegionRules::invite(const LandOwner& by, AreaId region,
                                             const std::vector<AreaId>& members) const {
    const auto* found = regions_.regions().find(region);
    if (found == nullptr) {
        return Refusal::NoSuchArea;
    }
    if (speaker_for(region) != by) {
        return Refusal::NotYours;
    }
    auto changed = *found;
    for (const auto member : members) {
        if (const auto refusal = refusal_to_join(member, found->kind)) {
            return *refusal;
        }
        if (changed.has_member(member)) {
            return Refusal::AlreadyMember;
        }
        if (!changed.has_invited(member)) {
            changed.invited.push_back(member);
        }
    }
    Changes<Region> changes;
    changes.put.push_back(std::move(changed));
    return changes;
}

Outcome<Changes<Region>> RegionRules::accept(const LandOwner& by, AreaId region,
                                             AreaId member) const {
    const auto* found = regions_.regions().find(region);
    if (found == nullptr) {
        return Refusal::NoSuchArea;
    }
    if (speaker_for(member) != by) {
        return Refusal::NotYours;
    }
    if (!found->has_invited(member)) {
        return Refusal::NotInvited;
    }
    auto changes = without(member);
    auto joined = *found;
    std::erase(joined.invited, member);
    joined.members.push_back(member);
    changes.append({.put = {std::move(joined)}, .gone = {}});
    return changes;
}

Outcome<Changes<Region>> RegionRules::leave(const LandOwner& by, AreaId member) const {
    if (speaker_for(member) != by) {
        return Refusal::NotYours;
    }
    if (regions_.region_of(member) == nullptr) {
        return Refusal::NotMember;
    }
    return without(member);
}

Outcome<Changes<Region>> RegionRules::split(const LandOwner& by, AreaId member,
                                            const std::vector<AreaId>& others,
                                            const std::string& name) const {
    const auto* from = regions_.region_of(member);
    if (from == nullptr) {
        return Refusal::NotMember;
    }
    if (speaker_for(member) != by) {
        return Refusal::NotYours;
    }
    if (!is_name(name)) {
        return Refusal::BadName;
    }
    if (!std::ranges::all_of(others, [&](AreaId other) {
            return other != member && from->has_member(other);
        })) {
        return Refusal::NotMember;
    }
    auto changes = without(member);
    changes.append({.put = {{.id = ids_.take<AreaId>(),
                             .kind = from->kind,
                             .name = name,
                             .members = {member},
                             .invited = others}},
                    .gone = {}});
    return changes;
}

Outcome<Changes<Region>> RegionRules::merge(const LandOwner& by, AreaId region,
                                            AreaId from) const {
    const auto* other = regions_.regions().find(from);
    if (other == nullptr) {
        return Refusal::NoSuchArea;
    }
    if (region == from) {
        return Refusal::AlreadyMember;
    }
    return invite(by, region, other->members);
}

}  // namespace vw::land
