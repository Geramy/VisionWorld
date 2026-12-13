#pragma once

#include "../Office/OfficeFixture.hpp"

#include <VWLand/Office/ThingCommands.hpp>

namespace vw::land {

/// An office where people put things on their land.
class ThingsFixture : public OfficeFixture {
protected:
    inline static const CityPlace kCity = kCities.at(2, -3);

    [[nodiscard]] static things::ThingPose at(float x, float z) {
        return {.place = things::ThingPlace::at({x, 10.0F, z})};
    }

    /// Returns the new thing.
    Outcome<LandChanges> place(PersonId by, const things::ThingPose& pose,
                               const things::ThingForm& form = {}, float highest = 1.0F) {
        return ask(by, &ThingCommands::place, kCity, form, pose, highest);
    }
    ThingId placed(PersonId by, const things::ThingPose& pose) {
        const auto outcome = place(by, pose);
        EXPECT_TRUE(outcome);
        return outcome ? outcome->things.put.front().key() : ThingId{};
    }
    std::optional<Refusal> objection(const Outcome<LandChanges>& outcome) {
        return outcome ? std::nullopt : std::optional{outcome.refusal()};
    }
    std::optional<Refusal> move(PersonId by, ThingId id, const things::ThingPose& pose) {
        return run(by, &ThingCommands::change, id, thing(id)->form, pose, 1.0F);
    }
    std::optional<Refusal> remove(PersonId by, ThingId id) {
        return run(by, &ThingCommands::remove, id);
    }

    [[nodiscard]] const things::Thing* thing(ThingId id) const {
        const auto* found = office_.books().things.things().find(id);
        return found == nullptr ? nullptr : &found->thing;
    }

    void let(PersonId person, AreaId area, const ActionSet& actions) {
        ASSERT_EQ(run(kAnn, &AreaCommands::give, area, person, Grant{actions, {}}), std::nullopt);
    }
};

}  // namespace vw::land
