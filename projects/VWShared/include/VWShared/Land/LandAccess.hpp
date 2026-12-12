#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Land/Grant.hpp>
#include <VWShared/Land/Subject.hpp>

#include <cstddef>
#include <string>
#include <vector>

namespace vw::land {

/// Who may do what on a piece of land, for those who manage it. Its owner is not in it.
struct LandAccess {
    /// Of grants and bans together.
    static constexpr std::size_t kMaxEntries = 500;

    struct Given {
        [[nodiscard]] bool operator==(const Given&) const = default;

        Subject to;
        Grant grant;
        /// Of the person, group, city or state. Empty when it is not known.
        std::string name;
    };
    struct Ban {
        [[nodiscard]] bool operator==(const Ban&) const = default;

        PersonId person{};
        Term term;
        std::string name;
    };

    [[nodiscard]] bool operator==(const LandAccess&) const = default;

    AreaId area{};
    std::vector<Given> given;
    std::vector<Ban> bans;
};

}  // namespace vw::land
