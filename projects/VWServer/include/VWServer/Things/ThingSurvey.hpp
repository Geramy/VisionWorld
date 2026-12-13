#pragma once

#include <VWLand/Core/Outcome.hpp>
#include <VWServer/Land/LandStore.hpp>
#include <VWShared/Land/CityPlace.hpp>
#include <VWShared/Things/Thing.hpp>

namespace vw::server {

/// What the rules about things have to know of the world and cannot see themselves.
class ThingSurvey {
public:
    /// `from` is where the player stands.
    ThingSurvey(const LandStore& ground, const wire::WorldPosition& from, float reach_metres)
        : ground_(ground), from_(from), reach_metres_(reach_metres) {}

    /// How far the highest corner of a thing would be above the ground under its middle.
    /// Refused when that is too far from the player.
    [[nodiscard]] land::Outcome<float> highest_metres(const land::CityPlace& city,
                                                      const things::ThingForm& form,
                                                      const things::ThingPose& pose) const;

private:
    const LandStore& ground_;
    wire::WorldPosition from_;
    float reach_metres_;
};

}  // namespace vw::server
