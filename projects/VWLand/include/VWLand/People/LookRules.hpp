#pragma once

#include <VWLand/Core/Outcome.hpp>
#include <VWLand/People/People.hpp>
#include <VWShared/Avatar/AvatarLook.hpp>

namespace vw::land {

/// How people may look. What is impossible for any look is refused before it gets here;
/// see avatar::LookWire.
class LookRules {
public:
    explicit LookRules(const People& people) : people_(people) {}

    [[nodiscard]] Outcome<PeopleChanges> wear(PersonId by, const avatar::AvatarLook& look) const;

private:
    const People& people_;
};

}  // namespace vw::land
