#include <VWShared/Things/CityFrame.hpp>

namespace vw::things {

wire::WorldPosition CityFrame::world(const ThingPlace& place) const {
    const auto metres = place.metres();
    return {city_.x, city_.z, wire::Vec3{metres.x, metres.y, metres.z}};
}

avatar::Vector3 CityFrame::local(const wire::WorldPosition& position) const {
    const auto offset =
        offset_between({city_.x, city_.z, wire::Vec3{0.0F, 0.0F, 0.0F}}, position);
    return {offset.x(), offset.y(), offset.z()};
}

}  // namespace vw::things
