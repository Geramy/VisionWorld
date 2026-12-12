#pragma once

#include <VWLand/Core/Term.hpp>
#include <VWShared/Core/Ids.hpp>

#include <optional>

namespace vw::land {

/// Someone with an account. When the record is gone, so is the person.
struct Person {
    using Key = PersonId;

    [[nodiscard]] PersonId key() const { return id; }
    [[nodiscard]] bool is_suspended(Time now) const { return suspended && suspended->holds_at(now); }
    [[nodiscard]] bool operator==(const Person&) const = default;

    PersonId id{};
    /// Set to keep everyone else safe. It beats every right, also that of an owner.
    std::optional<Term> suspended;
};

}  // namespace vw::land
