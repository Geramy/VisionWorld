#pragma once

#include <VWLand/Access/AccessBook.hpp>
#include <VWLand/Access/Answer.hpp>
#include <VWLand/Access/Request.hpp>
#include <VWLand/Areas/LandMap.hpp>
#include <VWLand/People/People.hpp>
#include <VWLand/Regions/RegionMap.hpp>

#include <optional>

namespace vw::land {

/// Decides who may do what where. Someone without an account is a guest, who may enter
/// where everyone may and nothing else. The first rule that says something decides, in
/// the order of `Reason`; what no rule allows is refused.
class PermissionResolver {
public:
    PermissionResolver(const LandMap& land, const RegionMap& regions, const People& people,
                       const AccessBook& access)
        : land_(land), regions_(regions), people_(people), access_(access) {}

    /// For something that happens at one point.
    [[nodiscard]] Answer explain(const Request& request) const;

    /// For something with a size, such as a building or a giant, which reaches
    /// `half_x` and `half_z` metres around the point. All land below must allow it.
    [[nodiscard]] Answer explain(const Request& request, float half_x, float half_z) const;

    /// Whether the person has a right on an area, wherever on it.
    [[nodiscard]] Answer explain_on(const LandArea& area, PersonId person, Action action,
                                    Time now) const;

private:
    [[nodiscard]] Answer explain_at(const LandArea* area, const Request& request) const;
    /// Empty when the request may be looked at.
    [[nodiscard]] std::optional<Reason> stopped_before(const Request& request) const;
    [[nodiscard]] std::optional<Reason> stopped(PersonId person, Action action, Time now) const;
    [[nodiscard]] bool is_within_limits(const LandArea& area, const Request& request) const;
    [[nodiscard]] std::optional<Reason> given(const LandArea& area, PersonId person,
                                              Action action, Time now) const;
    [[nodiscard]] bool is_in(const Subject& subject, const LandArea& area, PersonId person) const;
    [[nodiscard]] bool owns_land_in(AreaId region, PersonId person) const;

    const LandMap& land_;
    const RegionMap& regions_;
    const People& people_;
    const AccessBook& access_;
};

}  // namespace vw::land
