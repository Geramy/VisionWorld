#include <VWLoose/News/LooseWire.hpp>
#include <VWLoose/Things/LooseCatalogue.hpp>

#include <tuple>

namespace vw::loose {

wire::LooseThing LooseWire::write(const physics::BodyView& view) {
    const auto [place, turn, speed, spin] =
        std::tie(view.place, view.turn, view.speed, view.spin);
    return {place.x, place.y, place.z, turn.x, turn.y, turn.z, turn.w, speed.x, speed.y, speed.z,
            spin.x, spin.y, spin.z, static_cast<std::uint32_t>(view.card.body),
            static_cast<std::uint16_t>(view.card.kind),
            static_cast<std::uint8_t>(view.is_asleep ? 1 : 0), 0};
}

std::optional<physics::BodyView> LooseWire::read(const wire::LooseThing& thing) {
    if (!LooseCatalogue::has(LooseKind{thing.kind()})) {
        return std::nullopt;
    }
    physics::BodyView view;
    view.card = {physics::BodyId{thing.thing()}, physics::KindId{thing.kind()}};
    view.place = {thing.x(), thing.y(), thing.z()};
    view.turn = {thing.turn_x(), thing.turn_y(), thing.turn_z(), thing.turn_w()};
    view.speed = {thing.speed_x(), thing.speed_y(), thing.speed_z()};
    view.spin = {thing.spin_x(), thing.spin_y(), thing.spin_z()};
    view.is_asleep = thing.is_asleep() != 0;
    return view;
}

wire::LooseHand LooseWire::write(const Hold& hold, std::uint32_t count) {
    const auto [place, turn, speed, spin] =
        std::tie(hold.wish.place, hold.wish.turn, hold.wish.speed, hold.wish.spin);
    return {place.x, place.y, place.z, count, static_cast<std::uint32_t>(hold.thing),
            turn.x,  turn.y,  turn.z,  turn.w, speed.x, speed.y, speed.z, spin.x, spin.y, spin.z,
            static_cast<std::uint8_t>(hold.hand)};
}

physics::Pull LooseWire::read(const wire::LooseHand& hand) {
    physics::Pull pull;
    pull.place = {hand.x(), hand.y(), hand.z()};
    pull.turn = physics::Turn{hand.turn_x(), hand.turn_y(), hand.turn_z(), hand.turn_w()}
                    .normalized();
    pull.speed = {hand.speed_x(), hand.speed_y(), hand.speed_z()};
    pull.spin = {hand.spin_x(), hand.spin_y(), hand.spin_z()};
    return pull;
}

}  // namespace vw::loose
