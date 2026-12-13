#pragma once

#include <VWShared/Avatar/AvatarLook.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Friends/Openness.hpp>
#include <VWShared/Land/Term.hpp>

#include <optional>
#include <string>

namespace vw::land {

/// Someone with an account. When the record is gone, so is the person.
struct Person {
    using Key = PersonId;

    [[nodiscard]] PersonId key() const { return id; }
    [[nodiscard]] bool is_suspended(Time now) const { return suspended && suspended->holds_at(now); }
    [[nodiscard]] bool operator==(const Person&) const = default;

    PersonId id{};
    /// What they called themselves when they were here last. Others may have the same.
    std::string name;
    /// Set to keep everyone else safe. It beats every right, also that of an owner.
    std::optional<Term> suspended;
    /// What friends may see of them, unless a friendship says otherwise.
    Openness openness = Openness::Nothing;
    /// Empty until they choose.
    std::optional<avatar::AvatarLook> look{};
    /// Nobody sees what they put on land, and they can put nothing more there.
    bool has_hidden_things = false;
};

}  // namespace vw::land
