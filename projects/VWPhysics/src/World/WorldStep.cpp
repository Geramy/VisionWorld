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

void WorldState::move_in_tree(const SpareThreads& threads) {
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
    remove_lost_pairs(threads);
    for (const auto slot : movers_) {
        bodies[slot].is_mover = false;
    }
}

/// Pairs whose boxes have come apart.
void WorldState::remove_lost_pairs(const SpareThreads& threads) {
    const auto& bodies = memory_.table.bodies;
    const auto pairs = memory_.pairs.pairs();
    noted_.clear();
    notes_.gather(threads, pairs.size(), noted_,
                  [&](const Share& share, std::vector<std::uint32_t>& lost) {
        for (auto i = share.first; i < share.last; ++i) {
            const auto& a = bodies[pairs[i].a];
            const auto& b = bodies[pairs[i].b];
            if ((a.is_mover || b.is_mover) &&
                !memory_.tree.bounds_of(a.leaf).meets(memory_.tree.bounds_of(b.leaf))) {
                lost.push_back(static_cast<std::uint32_t>(i));
            }
        }
    });
    for (const auto i : noted_) {
        if (pairs[i].is_touching) {
            desk_.ended(memory_.table, pairs[i]);
        }
        memory_.manifolds.give_back(pairs[i].manifold);
    }
    memory_.pairs.remove(noted_);
}

NeighboursJob WorldState::neighbours_job() {
    constexpr std::size_t kUsual = 16;
    // It only grows. To clear it in each step would take longer than the search.
    if (room_.size() < movers_.size() * kUsual) {
        room_.resize(movers_.size() * kUsual);
    }
    found_.store(0, std::memory_order_relaxed);
    return {movers_, memory_.table.bodies, memory_.tree, room_, found_};
}

bool WorldState::has_no_room() {
    const auto found = found_.load(std::memory_order_relaxed);
    if (found > room_.size()) {
        room_.resize(found);
        return true;
    }
    candidates_.assign(room_.begin(), room_.begin() + found);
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
            settings_.step_seconds,    catalogue_.meshes()};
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
    const bool is_a_asleep = table.bodies[pair.a].is_asleep;
    const auto other = is_a_asleep ? pair.b : pair.a;
    const auto& flight = table.flights[other];
    if (!table.bodies[other].is_free() && flight.speed == Real3{} && flight.spin == Real3{}) {
        return false;
    }
    // It may have stood on the other one, which now falls away from under it, or is led away.
    const bool is_met = table.bodies[is_a_asleep ? pair.a : pair.b].is_unmet ||
                        !table.bodies[other].is_free();
    const auto& manifold = memory_.manifolds[pair.manifold];
    const auto& a = table.flights[pair.a];
    const auto& b = table.flights[pair.b];
    const auto seconds = settings_.step_seconds;
    for (std::uint32_t i = 0; i < manifold.count; ++i) {
        const auto& point = manifold.points[i];
        if (is_met && point.gap < kAlmost) {
            return true;
        }
        const auto apart = b.speed + table.gains[pair.b].speed * seconds +
                           b.spin.cross(point.arm - manifold.offset) - a.speed -
                           table.gains[pair.a].speed * seconds - a.spin.cross(point.arm);
        if (point.gap + apart.dot(manifold.normal) * seconds < kAlmost) {
            return true;
        }
    }
    return false;
}

void WorldState::wake_what_is_hit(const SpareThreads& threads) {
    auto pairs = memory_.pairs.pairs();
    const auto& bodies = memory_.table.bodies;
    noted_.clear();
    notes_.gather(threads, wanted_.size(), noted_,
                  [&](const Share& share, std::vector<std::uint32_t>& sleeping) {
        for (const auto i : std::span{wanted_}.subspan(share.first, share.size())) {
            pairs[i].is_done = true;
            if (bodies[pairs[i].a].is_asleep || bodies[pairs[i].b].is_asleep) {
                sleeping.push_back(i);
            }
        }
    });
    // One after the other, because who wakes may wake the next.
    for (const auto i : noted_) {
        if (is_hit(pairs[i])) {
            wake(bodies[pairs[i].a].is_asleep ? pairs[i].a : pairs[i].b);
        }
    }
}

}  // namespace vw::physics
