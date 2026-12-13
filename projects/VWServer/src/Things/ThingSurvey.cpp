#include <VWServer/Things/ThingSurvey.hpp>

#include <VWShared/Things/CityFrame.hpp>
#include <VWShared/Things/Footprint.hpp>

namespace vw::server {

land::Outcome<float> ThingSurvey::highest_metres(const land::CityPlace& city,
                                                 const things::ThingForm& form,
                                                 const things::ThingPose& pose) const {
    const things::CityFrame frame{city};
    const auto middle = frame.world(pose.place);
    if (length(offset_between(from_, middle)) > reach_metres_) {
        return land::Refusal::TooFarAway;
    }
    const auto ground = ground_.known_height_at(middle);
    if (!ground) {
        return land::Refusal::Busy;
    }
    const wire::WorldPosition under{middle.sector_x(), middle.sector_z(),
                                    wire::Vec3{middle.local().x(), *ground, middle.local().z()}};
    return things::Footprint::of(form, pose).high.y - frame.local(under).y;
}

}  // namespace vw::server
