#pragma once

#include <VWLand/Office/LandBooks.hpp>
#include <VWShared/Land/OwnArea.hpp>
#include <VWShared/Land/OwnGroup.hpp>

#include <cstddef>
#include <vector>

namespace vw::server {

/// What a person has.
struct OwnLand {
    /// The rest is left out, so that nobody's land fills their connection.
    static constexpr std::size_t kMaxAreas = 1'000;

    /// Their own land first, then that of the groups they are in.
    [[nodiscard]] static std::vector<land::OwnArea> areas_of(PersonId person,
                                                             const land::LandBooks& books);
    /// Those they are in first, then those they are invited to.
    [[nodiscard]] static std::vector<land::OwnGroup> groups_of(PersonId person,
                                                               const land::LandBooks& books);
};

}  // namespace vw::server
