#pragma once

#include <VWLand/Areas/LandMap.hpp>
#include <VWLand/Core/IdSource.hpp>
#include <VWLand/Core/Outcome.hpp>
#include <VWLand/Regions/RegionMap.hpp>

#include <optional>
#include <string>
#include <vector>

namespace vw::land {

/// How cities join into states and states into countries. Both sides agree to a
/// join, anyone may leave at any time, and nothing here touches land.
class RegionRules {
public:
    RegionRules(const LandMap& land, const RegionMap& regions, IdSource& ids)
        : land_(land), regions_(regions), ids_(ids) {}

    /// Who decides for a city, state or country. Empty when nobody does.
    [[nodiscard]] std::optional<LandOwner> speaker_for(AreaId area) const;

    /// A state with `member`, a city, in it, or a country with a state in it.
    [[nodiscard]] Outcome<Changes<Region>> found(const LandOwner& by, AreaId member,
                                                 const std::string& name) const;

    [[nodiscard]] Outcome<Changes<Region>> invite(const LandOwner& by, AreaId region,
                                                  const std::vector<AreaId>& members) const;

    /// `member` joins a region that invited it, and leaves the one it was in.
    [[nodiscard]] Outcome<Changes<Region>> accept(const LandOwner& by, AreaId region,
                                                  AreaId member) const;

    [[nodiscard]] Outcome<Changes<Region>> leave(const LandOwner& by, AreaId member) const;

    /// `member` leaves its region for a new one and invites `others` to follow.
    /// Nobody moves without accepting.
    [[nodiscard]] Outcome<Changes<Region>> split(const LandOwner& by, AreaId member,
                                                 const std::vector<AreaId>& others,
                                                 const std::string& name) const;

    /// Invites all members of `from`. It is gone when the last has accepted.
    [[nodiscard]] Outcome<Changes<Region>> merge(const LandOwner& by, AreaId region,
                                                 AreaId from) const;

    /// Takes a city or state out of its region, and out of the invitations to others,
    /// because it changed owner or is no more.
    [[nodiscard]] Changes<Region> remove(AreaId member) const;

private:
    /// Which kind of region takes `member`. Empty when there is no such city or state.
    [[nodiscard]] std::optional<RegionKind> kind_around(AreaId member) const;
    [[nodiscard]] std::optional<Refusal> refusal_to_join(AreaId member, RegionKind kind) const;
    [[nodiscard]] Changes<Region> without(AreaId member) const;

    const LandMap& land_;
    const RegionMap& regions_;
    IdSource& ids_;
};

}  // namespace vw::land
