#include <VWLoose/News/LooseMoveWire.hpp>
#include <VWLoose/Things/LooseCatalogue.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace vw::loose {
namespace {

constexpr double kMost = 32767.0;
constexpr double kPerNearMetre = 1024.0;
constexpr double kPerFarMetre = 256.0;
constexpr double kPerSpeed = 256.0;
constexpr double kSqrtHalf = 0.70710678118654752;

[[nodiscard]] std::int16_t pack(double value, double per_one) {
    return static_cast<std::int16_t>(std::lround(std::clamp(value * per_one, -kMost, kMost)));
}

struct SmallTurn {
    std::array<std::int16_t, 3> parts{};
    unsigned left_out = 0;
};

[[nodiscard]] SmallTurn pack_turn(const physics::Turn& turn) {
    const std::array<float, 4> all{turn.x, turn.y, turn.z, turn.w};
    SmallTurn small;
    for (unsigned i = 1; i < all.size(); ++i) {
        if (std::fabs(all[i]) > std::fabs(all[small.left_out])) {
            small.left_out = i;
        }
    }
    // A turn and its negative are the same turn.
    const auto sign = all[small.left_out] < 0.0F ? -1.0 : 1.0;
    std::size_t next = 0;
    for (unsigned i = 0; i < all.size(); ++i) {
        if (i != small.left_out) {
            small.parts[next++] = pack(sign * static_cast<double>(all[i]), kMost / kSqrtHalf);
        }
    }
    return small;
}

[[nodiscard]] physics::Turn read_turn(const SmallTurn& small) {
    std::array<double, 4> all{};
    auto squares = 0.0;
    std::size_t next = 0;
    for (unsigned i = 0; i < all.size(); ++i) {
        if (i != small.left_out) {
            all[i] = small.parts[next++] * kSqrtHalf / kMost;
            squares += all[i] * all[i];
        }
    }
    all[small.left_out] = std::sqrt(std::max(1.0 - squares, 0.0));
    return physics::Turn{static_cast<float>(all[0]), static_cast<float>(all[1]),
                         static_cast<float>(all[2]), static_cast<float>(all[3])}
        .normalized();
}

}  // namespace

std::optional<wire::LooseMove> LooseMoveWire::write(const physics::BodyView& view,
                                                    const globe::Place& origin, bool is_held) {
    const auto way = view.place - origin;
    const auto furthest = std::max({std::fabs(way.x), std::fabs(way.y), std::fabs(way.z)});
    if (furthest > kFarMetres) {
        return std::nullopt;
    }
    const bool is_far = furthest > kNearMetres;
    const auto per_metre = is_far ? kPerFarMetre : kPerNearMetre;
    const auto turn = pack_turn(view.turn);
    const auto flags = turn.left_out | (is_far ? kFar : 0U) | (is_held ? kHeld : 0U);
    const auto fast = [](float value) { return pack(static_cast<double>(value), kPerSpeed); };
    return wire::LooseMove{static_cast<std::uint32_t>(view.card.body),
                           static_cast<std::uint16_t>(view.card.kind),
                           pack(way.x, per_metre),
                           pack(way.y, per_metre),
                           pack(way.z, per_metre),
                           turn.parts[0],
                           turn.parts[1],
                           turn.parts[2],
                           fast(view.speed.x),
                           fast(view.speed.y),
                           fast(view.speed.z),
                           fast(view.spin.x),
                           fast(view.spin.y),
                           fast(view.spin.z),
                           static_cast<std::uint8_t>(flags),
                           0};
}

std::optional<physics::BodyView> LooseMoveWire::read(const wire::LooseMove& move,
                                                     const globe::Place& origin) {
    if (!LooseCatalogue::has(LooseKind{move.kind()}) || move.thing() == 0) {
        return std::nullopt;
    }
    const auto per_metre = (move.flags() & kFar) != 0 ? kPerFarMetre : kPerNearMetre;
    const auto slow = [](std::int16_t value) {
        return static_cast<float>(value / kPerSpeed);
    };
    constexpr unsigned kLeftOut = 3;
    physics::BodyView view;
    view.card = {physics::BodyId{move.thing()}, physics::KindId{move.kind()}};
    view.place = globe::Place::at(origin.from_centre() +
                                  globe::Vector{move.x() / per_metre, move.y() / per_metre,
                                                move.z() / per_metre});
    view.turn = read_turn({{move.turn_a(), move.turn_b(), move.turn_c()}, move.flags() & kLeftOut});
    view.speed = {slow(move.speed_x()), slow(move.speed_y()), slow(move.speed_z())};
    view.spin = {slow(move.spin_x()), slow(move.spin_y()), slow(move.spin_z())};
    if (!view.place.is_valid()) {
        return std::nullopt;
    }
    return view;
}

}  // namespace vw::loose
