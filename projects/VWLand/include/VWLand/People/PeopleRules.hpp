#pragma once

#include <VWLand/Core/Outcome.hpp>
#include <VWLand/People/People.hpp>

#include <optional>

namespace vw::land {

/// How accounts come and go.
class PeopleRules {
public:
    explicit PeopleRules(const People& people) : people_(people) {}

    [[nodiscard]] Outcome<PeopleChanges> enrol(PersonId person) const;

    /// Takes someone out of all friendships, blocks and groups as well. The longest-standing
    /// member follows the last head of a group, and an empty group is gone.
    [[nodiscard]] Outcome<PeopleChanges> remove(PersonId person) const;

    /// `nullopt` ends a suspension.
    [[nodiscard]] Outcome<PeopleChanges> suspend(PersonId person,
                                                 const std::optional<Term>& term) const;
    [[nodiscard]] Outcome<PeopleChanges> hide_things(PersonId person, bool is_hidden) const;

private:
    const People& people_;
};

}  // namespace vw::land
