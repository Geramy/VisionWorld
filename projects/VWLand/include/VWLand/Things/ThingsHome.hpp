#pragma once

#include <VWLand/Office/LandBooks.hpp>

namespace vw::land {

/// What becomes of things when the land under them gets another owner. Those of the old
/// owner go home with them. On land that nobody owns any more nothing stays. Of people who
/// are removed nothing is kept anywhere.
class ThingsHome {
public:
    explicit ThingsHome(const LandBooks& books) : books_(books) {}

    /// Adds to `changes` what follows from what they do to land and people.
    void follow(LandChanges& changes) const;

private:
    /// The person, or a member of the group.
    [[nodiscard]] bool belongs_to(PersonId person, const LandOwner& owner) const;
    [[nodiscard]] bool stays(const PlacedThing& placed, const LandArea& before,
                             const AreaChanges& land) const;

    const LandBooks& books_;
};

}  // namespace vw::land
