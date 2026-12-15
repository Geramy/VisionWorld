#include <VWServer/Things/ThingSurvey.hpp>

#include <VWShared/Things/CityFrame.hpp>
#include <VWShared/Things/Footprint.hpp>

namespace vw::server {

land::Outcome<float> ThingSurvey::highest_metres(const land::CityPlace& city,
                                                 const things::ThingForm& form,
                                                 const things::ThingPose& pose) const {
    const things::CityFrame frame{city};
    const auto middle = frame.world(pose.place);
    const auto reach = reach_metres_ + form.reach_metres();
    if (metres_between(from_, middle) > reach) {
        return land::Refusal::TooFarAway;
    }
    const auto ground = ground_.known_height_at(middle);
    if (!ground) {
        return land::Refusal::Busy;
    }
    return things::Footprint::of(form, pose).high.y - frame.local(at_height(middle, *ground)).y;
}

}  // namespace vw::server
