#include <VWShared/Packets/Objects/ThingWire.hpp>

#include <cstdint>

namespace vw::packets {

wire::ThingBody ThingWire::write(const things::ThingForm& form, const things::ThingPose& pose) {
    const auto& [place, turn] = pose;
    return {place.x,     place.y,     place.z,
            form.size.x, form.size.y, form.size.z,
            form.color,  turn.x,      turn.y,
            turn.z,      turn.w,      static_cast<std::uint8_t>(form.shape),
            static_cast<std::uint8_t>(form.material)};
}

std::optional<ThingWire::Body> ThingWire::read(const wire::ThingBody& body) {
    const Body read{
        .form = {.shape = things::Shape{body.shape()},
                 .material = things::Material{body.material()},
                 .color = body.color(),
                 .size = {.x = body.size_x(), .y = body.size_y(), .z = body.size_z()}},
        .pose = {.place = {.x = body.x(), .y = body.y(), .z = body.z()},
                 .turn = {.x = body.turn_x(),
                          .y = body.turn_y(),
                          .z = body.turn_z(),
                          .w = body.turn_w()}}};
    return read.form.is_valid() && read.pose.is_valid() ? std::optional{read} : std::nullopt;
}

wire::Thing ThingWire::write(const things::Thing& thing) {
    return {static_cast<std::uint64_t>(thing.id), static_cast<std::uint64_t>(thing.owner),
            write(thing.form, thing.pose), static_cast<std::uint8_t>(thing.hold)};
}

std::optional<things::Thing> ThingWire::read(const wire::Thing& thing) {
    const auto body = read(thing.body());
    if (!body) {
        return std::nullopt;
    }
    const things::Thing read{.id = ThingId{thing.id()},
                             .form = body->form,
                             .pose = body->pose,
                             .hold = things::Hold{thing.hold()},
                             .owner = PersonId{thing.owner()}};
    return read.is_valid() ? std::optional{read} : std::nullopt;
}

}  // namespace vw::packets
