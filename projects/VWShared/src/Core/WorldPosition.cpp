#include <VWShared/Core/WorldPosition.hpp>

#include <VWShared/Core/WaysFrom.hpp>
#include <VWShared/Globe/LocalFrame.hpp>

namespace vw {
namespace {

using globe::LocalFrame;
using globe::Vector;

}  // namespace

wire::Vec3 offset_between(const wire::WorldPosition& from, const wire::WorldPosition& to) {
    return WaysFrom{from}.to(to);
}

wire::WorldPosition moved_by(const wire::WorldPosition& position, const wire::Vec3& offset) {
    const auto start = place_of(position);
    const auto frame = LocalFrame::facing_north(start);
    return position_of(start.moved(frame.turn_to(Vector{offset.x(), 0.0, offset.z()}), offset.y()));
}

float metres_between(const wire::WorldPosition& a, const wire::WorldPosition& b) {
    return static_cast<float>((place_of(b) - place_of(a)).length());
}

float height_of(const wire::WorldPosition& position) {
    return static_cast<float>(place_of(position).height());
}

wire::WorldPosition at_height(const wire::WorldPosition& position, float metres) {
    return position_of(globe::Place::above(place_of(position).up(), metres));
}

float length(const wire::Vec3& v) {
    return std::hypot(v.x(), v.y(), v.z());
}

}  // namespace vw
