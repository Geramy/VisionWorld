#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Land/Term.hpp>

#include <cstdint>
#include <optional>

namespace vw::land {

/// What those who run the world decided about a person, until the server has done it.
struct SuspensionOrder {
    [[nodiscard]] bool operator==(const SuspensionOrder&) const = default;

    std::int64_t id = 0;
    PersonId person{};
    /// Empty when they may come in again.
    std::optional<Term> term;
};

}  // namespace vw::land
