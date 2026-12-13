#include <VWPhysics/World/WorldState.hpp>

#include <algorithm>

namespace vw::physics {

void WorldState::wake(std::uint32_t slot) {
    if (!memory_.table.bodies[slot].is_asleep) {
        return;
    }
    const auto first = newcomers_.size();
    memory_.sleepers.wake(memory_.table, slot, newcomers_, memory_.returning);
    for (const auto woken : std::span{newcomers_}.subspan(first)) {
        memory_.table.flights[woken].still_for = 0.0F;
        memory_.awake.push_back(woken);
        shelf_.forget_seat(woken);
        desk_.woke_up(memory_.table.bodies[woken].card);
    }
}

void WorldState::wake_around(const Bounds& bounds) {
    std::vector<std::uint32_t> near;
    memory_.tree.each_meeting(bounds, [&near](std::uint32_t slot) { near.push_back(slot); });
    std::ranges::sort(near, {}, [this](std::uint32_t slot) { return memory_.table.id(slot); });
    for (const auto slot : near) {
        wake(slot);
        memory_.table.bodies[slot].is_mover = memory_.table.bodies[slot].motion != Motion::Fixed;
    }
}

/// Lets what is awake find a thing that has come without waking anybody.
void WorldState::look_again_around(const Bounds& bounds) {
    auto& bodies = memory_.table.bodies;
    memory_.tree.each_meeting(bounds, [&bodies](std::uint32_t slot) {
        bodies[slot].is_mover = bodies[slot].is_mover || bodies[slot].is_awake();
    });
}

void WorldState::return_pairs() {
    PairBook::sort(memory_.returning);
    memory_.pairs.merge(memory_.returning);
    memory_.returning.clear();
}

void WorldState::remove_pairs_of(std::uint32_t slot) {
    return_pairs();
    memory_.pairs.remove_if([&](const Pair& pair) {
        if (pair.a != slot && pair.b != slot) {
            return false;
        }
        memory_.manifolds.give_back(pair.manifold);
        return true;
    });
}

void WorldState::put_to_sleep() {
    const auto& table = memory_.table;
    bool has_slept = false;
    for (const auto& group : grouper_.groups()) {
        const auto members =
            grouper_.members().subspan(group.first_member, group.last_member - group.first_member);
        const bool is_still = std::ranges::all_of(members, [&](std::uint32_t motion) {
            return table.flights[memory_.awake[motion - 1]].still_for >=
                   settings_.seconds_until_sleep;
        });
        if (!is_still) {
            continue;
        }
        has_slept = true;
        const auto together = memory_.sleepers.new_group();
        for (const auto motion : members) {
            const auto slot = memory_.awake[motion - 1];
            memory_.sleepers.add(together, memory_.table, slot);
            const auto& body = table.bodies[slot];
            memory_.tree.move(body.leaf, BoundsJob::tight(body.shape, table.stands[slot]));
            desk_.fell_asleep(body.card);
        }
    }
    if (has_slept) {
        rest_pairs();
        std::erase_if(memory_.awake,
                      [&table](std::uint32_t slot) { return table.bodies[slot].is_asleep; });
    }
}

/// Pairs of which nobody is awake leave the steps. Those that only were near each other are
/// found again when one of them wakes up.
void WorldState::rest_pairs() {
    const auto& bodies = memory_.table.bodies;
    memory_.pairs.remove_if([&](const Pair& pair) {
        const auto& a = bodies[pair.a];
        const auto& b = bodies[pair.b];
        if (a.is_awake() || b.is_awake()) {
            return false;
        }
        const bool is_together = !a.is_free() || !b.is_free() || a.sleep_group == b.sleep_group;
        if (is_together && memory_.manifolds[pair.manifold].count > 0) {
            memory_.sleepers.add(a.is_free() ? a.sleep_group : b.sleep_group, pair);
        } else {
            memory_.manifolds.give_back(pair.manifold);
        }
        return true;
    });
}

}  // namespace vw::physics
