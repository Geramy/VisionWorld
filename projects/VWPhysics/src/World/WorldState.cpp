#include <VWPhysics/Core/Symmetric3.hpp>
#include <VWPhysics/Shapes/MassOf.hpp>
#include <VWPhysics/World/WorldState.hpp>

#include <algorithm>
#include <cmath>

namespace vw::physics {
namespace {

[[nodiscard]] bool is_number(const Real3& v) { return std::isfinite(v.dot(v)); }

[[nodiscard]] bool is_turn(const Turn& turn) {
    constexpr float kSlack = 0.01F;
    const auto squared = turn.x * turn.x + turn.y * turn.y + turn.z * turn.z + turn.w * turn.w;
    return std::fabs(squared - 1.0F) < kSlack;
}

}  // namespace

WorldState::WorldState(Catalogue catalogue, const Settings& settings)
    : catalogue_(std::move(catalogue)),
      settings_(settings),
      materials_(catalogue_.all_materials()),
      desk_(settings) {
    if (const auto* ground = catalogue_.find(settings.ground)) {
        ground_ = *ground;
    }
}

Refusal WorldState::put(const Thing& thing) {
    const auto id = thing.card.body;
    auto& table = memory_.table;
    if (id == kGround || table.find(id) != BodyTable::kNone) {
        return Refusal::NumberTaken;
    }
    if (table.count() >= settings_.most_bodies) {
        return Refusal::TooMany;
    }
    const auto* kind = thing.made ? &*thing.made : catalogue_.find(thing.card.kind);
    if (kind == nullptr) {
        return Refusal::UnknownNumber;
    }
    if (const auto refusal = catalogue_.check(*kind); refusal != Refusal::None) {
        return refusal;
    }
    if (!thing.place.is_valid() || !is_turn(thing.turn) || !is_number(thing.speed) ||
        !is_number(thing.spin)) {
        return Refusal::BadValue;
    }

    Body body;
    body.card = thing.card;
    body.shape = catalogue_.shape_of(*kind);
    body.material = kind->material;
    body.motion = kind->motion;
    if (body.is_free()) {
        const auto density = materials_[static_cast<std::size_t>(kind->material)].density;
        const auto mass = MassOf::shape(body.shape, catalogue_.hulls(), density, kind->kilograms);
        body.kilograms = mass.kilograms;
        body.lightness = 1.0F / mass.kilograms;
        body.ease = {1.0F / mass.inertia.x, 1.0F / mass.inertia.y, 1.0F / mass.inertia.z};
        body.ground_row = memory_.ground_manifolds.take();
    }
    const Stand stand{thing.place, thing.turn.normalized()};
    const bool moves = body.is_free();
    const auto slot = table.add(body, stand, {moves ? thing.speed : Real3{}, 0.0F,
                                              moves ? thing.spin : Real3{}, 0.0F});
    const auto bounds = BoundsJob::tight(body.shape, stand);
    const bool is_asleep = thing.is_at_rest && moves;
    if (is_asleep) {
        look_again_around(bounds);
    } else {
        wake_around(bounds);
    }
    table.bodies[slot].leaf = memory_.tree.add(bounds, slot);
    shelf_.forget_seat(slot);
    if (is_asleep) {
        memory_.sleepers.add(memory_.sleepers.new_group(), table, slot);
        table.bodies[slot].is_unmet = true;
    } else if (body.motion != Motion::Fixed) {
        table.bodies[slot].is_mover = true;
        memory_.awake.push_back(slot);
    }
    return Refusal::None;
}

void WorldState::remove(BodyId id) {
    const auto slot = memory_.table.find(id);
    if (slot == BodyTable::kNone) {
        return;
    }
    wake(slot);
    remove_pairs_of(slot);
    const auto& body = memory_.table.bodies[slot];
    const auto bounds = memory_.tree.bounds_of(body.leaf);
    memory_.tree.remove(body.leaf);
    if (body.is_free()) {
        memory_.ground_manifolds.give_back(body.ground_row);
    }
    std::erase(memory_.awake, slot);
    std::erase_if(pulls_, [slot](const Pulled& one) { return one.slot == slot; });
    memory_.table.remove(slot);
    wake_around(bounds);
}

std::optional<BodyView> WorldState::look_at(BodyId id) const {
    const auto slot = memory_.table.find(id);
    return slot == BodyTable::kNone ? std::nullopt : std::optional{memory_.table.view(slot)};
}

void WorldState::push(BodyId id, const Real3& impulse) {
    const auto slot = memory_.table.find(id);
    if (slot == BodyTable::kNone || !memory_.table.bodies[slot].is_free() || !is_number(impulse)) {
        return;
    }
    wake(slot);
    memory_.table.flights[slot].speed += impulse * memory_.table.bodies[slot].lightness;
}

void WorldState::twist(BodyId id, const Real3& angular_impulse) {
    const auto slot = memory_.table.find(id);
    if (slot == BodyTable::kNone || !memory_.table.bodies[slot].is_free() ||
        !is_number(angular_impulse)) {
        return;
    }
    wake(slot);
    const auto ease = Symmetric3::turned(memory_.table.bodies[slot].ease,
                                         memory_.table.stands[slot].turn);
    memory_.table.flights[slot].spin += ease.apply(angular_impulse);
}

void WorldState::lead(BodyId id, const globe::Place& place, const Turn& turn) {
    const auto slot = memory_.table.find(id);
    if (slot == BodyTable::kNone || memory_.table.bodies[slot].motion != Motion::Led ||
        !place.is_valid() || !is_turn(turn)) {
        return;
    }
    const auto& stand = memory_.table.stands[slot];
    auto& flight = memory_.table.flights[slot];
    const auto per_second = 1.0F / settings_.step_seconds;
    flight.speed = Real3::from(place - stand.place) * per_second;
    auto change = turn * stand.turn.back();
    if (change.w < 0.0F) {
        change = {-change.x, -change.y, -change.z, -change.w};
    }
    // What Turn::turned_by() makes of this is exactly the turn wanted.
    constexpr float kHalfAround = 0.01F;
    const auto w = change.w > kHalfAround ? change.w : kHalfAround;
    flight.spin = Real3{change.x, change.y, change.z} * (2.0F / w * per_second);
}

void WorldState::pull(BodyId id, const Pull& pull) {
    const auto slot = memory_.table.find(id);
    if (slot == BodyTable::kNone || !memory_.table.bodies[slot].is_free() || !pull.is_valid()) {
        return;
    }
    wake(slot);
    pulls_.push_back({slot, pull});
}

void WorldState::add_pulls() {
    auto& table = memory_.table;
    for (const auto& [slot, pull] : pulls_) {
        const auto more = pull.gain(table.bodies[slot], table.stands[slot], table.flights[slot],
                                    table.gains[slot], settings_.step_seconds);
        table.gains[slot].speed += more.speed;
        table.gains[slot].spin += more.spin;
        table.gains[slot].is_pushed = true;
    }
    pulls_.clear();
}

void WorldState::correct(BodyId id, const globe::Place& place, const Turn& turn,
                         const Real3& speed, const Real3& spin) {
    const auto slot = memory_.table.find(id);
    if (slot == BodyTable::kNone || !place.is_valid() || !is_turn(turn) || !is_number(speed) ||
        !is_number(spin)) {
        return;
    }
    wake(slot);
    auto& body = memory_.table.bodies[slot];
    memory_.table.stands[slot] = {place, turn.normalized()};
    if (body.is_free()) {
        memory_.table.flights[slot] = {speed, 0.0F, spin, 0.0F};
    }
    if (body.motion == Motion::Fixed) {
        wake_around(memory_.tree.bounds_of(body.leaf));
        const auto bounds = BoundsJob::tight(body.shape, memory_.table.stands[slot]);
        memory_.tree.move(body.leaf, bounds);
        wake_around(bounds);
    } else {
        body.is_mover = true;
    }
}

void WorldState::forget_ground(const globe::PieceId& piece) {
    shelf_.forget(piece);
    // A piece more than 20 m away cannot be under a thing that sleeps.
    const auto middle = piece.direction_at(globe::PieceId::kCells / 2, globe::PieceId::kCells / 2);
    const auto far = piece.cell_metres() * globe::PieceId::kCells * 1.5 +
                     static_cast<double>(Shape::kLargest);
    for (std::uint32_t slot = 0; slot < memory_.table.slots(); ++slot) {
        if (memory_.table.is_taken(slot) && memory_.table.bodies[slot].is_asleep) {
            const auto up = memory_.table.stands[slot].place.up();
            if ((up - middle).length() * globe::Ball::kRadiusMetres < far) {
                wake(slot);
            }
        }
    }
}

void WorldState::forget_pairs_of(BodyId id) {
    const auto slot = memory_.table.find(id);
    if (slot != BodyTable::kNone) {
        wake(slot);
        remove_pairs_of(slot);
        memory_.table.bodies[slot].is_mover = true;
        wake_around(memory_.tree.bounds_of(memory_.table.bodies[slot].leaf));
    }
}

void WorldState::go_back(const WorldMemory& memory) {
    memory_ = memory;
    pulls_.clear();
    shelf_.forget_seats();
    desk_.clear();
}

}  // namespace vw::physics
