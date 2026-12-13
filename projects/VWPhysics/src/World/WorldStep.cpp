#include <VWPhysics/World/WorldState.hpp>

#include <algorithm>

namespace vw::physics {

void WorldState::begin() {
    shelf_.next_step(memory_.table.slots());
    newcomers_ = memory_.awake;
    for (auto& pair : memory_.pairs.pairs()) {
        pair.is_done = false;
    }
}

bool WorldState::next_round() {
    round_.swap(newcomers_);
    newcomers_.clear();
    round_free_.clear();
    for (const auto slot : round_) {
        if (memory_.table.bodies[slot].is_free()) {
            round_free_.push_back(slot);
        }
    }
    for (auto& pair : memory_.returning) {
        pair.is_done = false;
    }
    return_pairs();
    return !round_.empty();
}

BoundsJob WorldState::bounds_job() {
    auto& table = memory_.table;
    return {round_,       table.stands,  table.flights,          table.gains,
            table.bodies, memory_.tree, settings_.step_seconds, boxes_};
}

void WorldState::move_in_tree() {
    auto& bodies = memory_.table.bodies;
    movers_.clear();
    for (std::size_t i = 0; i < round_.size(); ++i) {
        const auto slot = round_[i];
        if (bodies[slot].is_mover) {
            memory_.tree.move(bodies[slot].leaf, boxes_[i]);
            movers_.push_back(slot);
        }
    }
    if (movers_.empty()) {
        return;
    }
    memory_.pairs.remove_if([&](const Pair& pair) {
        const auto& a = bodies[pair.a];
        const auto& b = bodies[pair.b];
        if ((!a.is_mover && !b.is_mover) ||
            memory_.tree.bounds_of(a.leaf).meets(memory_.tree.bounds_of(b.leaf))) {
            return false;
        }
        if (pair.is_touching) {
            desk_.ended(memory_.table, pair);
        }
        memory_.manifolds.give_back(pair.manifold);
        return true;
    });
    for (const auto slot : movers_) {
        bodies[slot].is_mover = false;
    }
}

NeighboursJob WorldState::neighbours_job() {
    constexpr std::size_t kUsual = 16;
    const auto room = std::max(candidates_.capacity(), movers_.size() * kUsual);
    candidates_.resize(room);
    found_.store(0, std::memory_order_relaxed);
    return {movers_, memory_.table.bodies, memory_.tree, candidates_, found_};
}

bool WorldState::has_no_room() {
    const auto found = found_.load(std::memory_order_relaxed);
    if (found > candidates_.size()) {
        candidates_.reserve(found);
        return true;
    }
    candidates_.resize(found);
    return false;
}

float WorldState::travel_of(std::uint32_t slot) const {
    const auto seconds = settings_.step_seconds;
    const auto& speed = memory_.table.flights[slot].speed;
    return ((speed + memory_.table.gains[slot].speed * seconds) * seconds).length();
}

bool WorldState::needs_ground(std::uint32_t slot) {
    auto& body = memory_.table.bodies[slot];
    if (!body.is_free()) {
        return false;
    }
    if (memory_.table.stands[slot].place.height() > settings_.highest_ground) {
        shelf_.forget_seat(slot);
        body.is_waiting = false;
        return false;
    }
    return true;
}

PairContactsJob WorldState::pair_contacts_job() {
    wanted_.clear();
    const auto pairs = memory_.pairs.pairs();
    for (std::uint32_t i = 0; i < pairs.size(); ++i) {
        if (!pairs[i].is_done) {
            wanted_.push_back(i);
        }
    }
    const auto& table = memory_.table;
    return {wanted_,       pairs,      table.bodies,           table.stands,
            table.flights, materials_, catalogue_.hulls(),     memory_.manifolds.all(),
            settings_.step_seconds};
}

GroundContactsJob WorldState::ground_contacts_job() {
    auto& table = memory_.table;
    return {round_free_, table.bodies, table.stands, table.flights,
            table.gains, shelf_,       materials_,   ground_,
            catalogue_.hulls(), memory_.ground_manifolds.all(), settings_.step_seconds};
}

/// Whether one of them sleeps and the other will really meet it in this step.
bool WorldState::is_hit(const Pair& pair) const {
    constexpr float kAlmost = 0.005F;
    const auto& table = memory_.table;
    if (table.bodies[pair.a].is_asleep == table.bodies[pair.b].is_asleep) {
        return false;
    }
    // A hand that is held still does not wake what it holds.
    const auto other = table.bodies[pair.a].is_asleep ? pair.b : pair.a;
    const auto& flight = table.flights[other];
    if (!table.bodies[other].is_free() && flight.speed == Real3{} && flight.spin == Real3{}) {
        return false;
    }
    const auto& manifold = memory_.manifolds[pair.manifold];
    const auto& a = table.flights[pair.a];
    const auto& b = table.flights[pair.b];
    const auto seconds = settings_.step_seconds;
    for (std::uint32_t i = 0; i < manifold.count; ++i) {
        const auto& point = manifold.points[i];
        const auto apart = b.speed + table.gains[pair.b].speed * seconds +
                           b.spin.cross(point.arm - manifold.offset) - a.speed -
                           table.gains[pair.a].speed * seconds - a.spin.cross(point.arm);
        if (point.gap + apart.dot(manifold.normal) * seconds < kAlmost) {
            return true;
        }
    }
    return false;
}

void WorldState::wake_what_is_hit() {
    auto pairs = memory_.pairs.pairs();
    for (const auto i : wanted_) {
        auto& pair = pairs[i];
        pair.is_done = true;
        if (is_hit(pair)) {
            wake(memory_.table.bodies[pair.a].is_asleep ? pair.a : pair.b);
        }
    }
}

void WorldState::gather_motions() {
    const auto& table = memory_.table;
    auto& awake = memory_.awake;
    std::ranges::sort(awake, {}, [&table](std::uint32_t slot) { return table.id(slot); });
    motion_of_.assign(table.slots(), 0);
    motions_.assign(awake.size() + 1, {});
    masses_.assign(awake.size() + 1, {});
    is_free_.assign(awake.size() + 1, 0);
    for (std::uint32_t i = 0; i < awake.size(); ++i) {
        const auto slot = awake[i];
        const auto& body = table.bodies[slot];
        motion_of_[slot] = i + 1;
        is_free_[i + 1] = body.is_free() ? 1 : 0;
        if (body.is_waiting) {
            continue;
        }
        motions_[i + 1].speed = table.flights[slot].speed;
        motions_[i + 1].spin = table.flights[slot].spin;
        if (body.is_free()) {
            auto& mass = masses_[i + 1];
            mass.ease = Symmetric3::turned(body.ease, table.stands[slot].turn);
            mass.lightness = body.lightness;
            mass.is_free = 1.0F;
            mass.speed_gain = table.gains[slot].speed;
            mass.spin_gain = table.gains[slot].spin;
        }
    }
}

void WorldState::gather_groups() {
    gather_motions();
    grouper_.clear(memory_.awake.size());
    for (const auto& pair : memory_.pairs.pairs()) {
        const auto& a = memory_.table.bodies[pair.a];
        const auto& b = memory_.table.bodies[pair.b];
        if (memory_.manifolds[pair.manifold].count == 0 || a.is_asleep || b.is_asleep) {
            continue;
        }
        const Touch touch{motion_of_[pair.a], motion_of_[pair.b],       pair.manifold,
                          a.is_free() && !a.is_waiting, b.is_free() && !b.is_waiting, false, false};
        if (touch.is_a_free || touch.is_b_free) {
            grouper_.add(touch);
        }
    }
    for (std::uint32_t i = 0; i < memory_.awake.size(); ++i) {
        const auto& body = memory_.table.bodies[memory_.awake[i]];
        for (std::uint32_t k = 0; body.is_free() && k < body.ground_count; ++k) {
            const auto row = static_cast<std::uint32_t>(GroundTouch::kMostManifolds);
            grouper_.add({0, i + 1, body.ground_row * row + k, false, true, true, false});
        }
    }
    grouper_.finish(is_free_);
    is_solved_.assign(memory_.awake.size() + 1, 0);
    for (const auto& group : grouper_.touching()) {
        for (auto i = group.first_member; i < group.last_member; ++i) {
            is_solved_[grouper_.members()[i]] = 1;
        }
    }
}

SolverJob WorldState::solver_job() {
    return {motions_,
            masses_,
            memory_.manifolds.all(),
            memory_.ground_manifolds.all(),
            grouper_.touches(),
            grouper_.members(),
            grouper_.touching(),
            settings_.step_seconds,
            settings_.parts_per_step,
            settings_.bounce_speed};
}

MovementJob WorldState::movement_job() {
    auto& table = memory_.table;
    return {memory_.awake, motions_,     is_solved_,    table.bodies,           table.gains,
            table.stands,  table.flights, settings_.step_seconds, settings_.still_speed};
}

}  // namespace vw::physics
