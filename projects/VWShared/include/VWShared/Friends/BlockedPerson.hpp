#pragma once

#include <VWShared/Core/Ids.hpp>

#include <string>

namespace vw::land {

/// Someone a player blocked.
struct BlockedPerson {
    [[nodiscard]] bool operator==(const BlockedPerson&) const = default;

    PersonId person{};
    /// What they were called at that time.
    std::string name;
};

}  // namespace vw::land
