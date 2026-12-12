#pragma once

#include <VWShared/Land/Grant.hpp>
#include <VWShared/Land/LandAccess.hpp>
#include <VWShared/Land/Subject.hpp>

#include <cstddef>
#include <map>

namespace vw::land {

/// Who may do what on one area, beside its owner. What is not listed is not allowed.
struct AccessList {
    using Key = AreaId;

    static constexpr std::size_t kMaxEntries = LandAccess::kMaxEntries;

    /// New land: everyone may come and look.
    [[nodiscard]] static AccessList open_to_visitors(AreaId area) {
        return {.area = area, .grants = {{Everyone{}, {{Action::Enter}, {}}}}, .bans = {}};
    }

    [[nodiscard]] AreaId key() const { return area; }
    [[nodiscard]] std::size_t size() const { return grants.size() + bans.size(); }
    [[nodiscard]] bool bans_at(PersonId person, Time now) const {
        const auto ban = bans.find(person);
        return ban != bans.end() && ban->second.holds_at(now);
    }

    /// Only what both lists allow, and all that either bans.
    [[nodiscard]] AccessList narrowed_by(const AccessList& other) const;

    [[nodiscard]] AccessList without_ended(Time now) const;

    [[nodiscard]] bool operator==(const AccessList&) const = default;

    AreaId area{};
    std::map<Subject, Grant> grants;
    std::map<PersonId, Term> bans;
};

}  // namespace vw::land
