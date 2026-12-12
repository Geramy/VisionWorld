#pragma once

#include <VWShared/Core/Ids.hpp>

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

namespace vw::land {

enum class RegionKind : std::uint8_t {
    /// Joins cities.
    State,
    /// Joins states.
    Country,
};

/// Cities, or states, that chose to belong together. It has no say over the land
/// of its members.
struct Region {
    using Key = AreaId;

    [[nodiscard]] AreaId key() const { return id; }
    [[nodiscard]] bool has_member(AreaId area) const {
        return std::ranges::find(members, area) != members.end();
    }
    [[nodiscard]] bool has_invited(AreaId area) const {
        return std::ranges::find(invited, area) != invited.end();
    }
    /// The member that has been in it the longest speaks for all.
    [[nodiscard]] AreaId leader() const { return members.front(); }
    [[nodiscard]] bool operator==(const Region&) const = default;

    AreaId id{};
    RegionKind kind = RegionKind::State;
    std::string name;
    /// In the order they joined, and never empty.
    std::vector<AreaId> members;
    std::vector<AreaId> invited;
};

}  // namespace vw::land
