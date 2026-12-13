#include <VWPhysics/World/WorldState.hpp>

#include <algorithm>

namespace vw::physics {

void WorldState::gather_motions(const SpareThreads& threads) {
    const auto& table = memory_.table;
    auto& awake = memory_.awake;
    const auto id = [&table](std::uint32_t slot) { return table.id(slot); };
    if (!std::ranges::is_sorted(awake, {}, id)) {
        std::ranges::sort(awake, {}, id);
    }
    motion_of_.assign(table.slots(), 0);
    motions_.assign(awake.size() + 1, {});
    masses_.assign(awake.size() + 1, {});
    is_free_.assign(awake.size() + 1, 0);
    constexpr std::size_t kPiece = 512;
    threads.each(awake.size(), kPiece, [this](const Share& share) {
        for (auto i = share.first; i < share.last; ++i) {
            gather_motion(static_cast<std::uint32_t>(i + 1), memory_.awake[i]);
        }
    });
}

void WorldState::gather_motion(std::uint32_t motion, std::uint32_t slot) {
    const auto& table = memory_.table;
    const auto& body = table.bodies[slot];
    motion_of_[slot] = motion;
    is_free_[motion] = body.is_free() ? 1 : 0;
    if (body.is_waiting) {
        return;
    }
    motions_[motion].speed = table.flights[slot].speed;
    motions_[motion].spin = table.flights[slot].spin;
    if (body.is_free()) {
        auto& mass = masses_[motion];
        mass.ease = Symmetric3::turned(body.ease, table.stands[slot].turn);
        mass.lightness = body.lightness;
        mass.is_free = 1.0F;
        mass.speed_gain = table.gains[slot].speed;
        mass.spin_gain = table.gains[slot].spin;
    }
}

void WorldState::look_at_pairs(const Share& share, std::vector<Touch>& touches) const {
    const auto pairs = memory_.pairs.pairs().subspan(share.first, share.size());
    for (const auto& pair : pairs) {
        const auto& a = memory_.table.bodies[pair.a];
        const auto& b = memory_.table.bodies[pair.b];
        if (a.is_asleep || b.is_asleep || memory_.manifolds[pair.manifold].count == 0) {
            continue;
        }
        const Touch touch{motion_of_[pair.a], motion_of_[pair.b],       pair.manifold,
                          a.is_free() && !a.is_waiting, b.is_free() && !b.is_waiting, false, false};
        if (touch.is_a_free || touch.is_b_free) {
            touches.push_back(touch);
        }
    }
}

void WorldState::look_at_ground(const Share& share, std::vector<Touch>& touches) const {
    for (auto i = share.first; i < share.last; ++i) {
        const auto& body = memory_.table.bodies[memory_.awake[i]];
        for (std::uint32_t k = 0; body.is_free() && k < body.ground_count; ++k) {
            const auto row = static_cast<std::uint32_t>(GroundTouch::kMostManifolds);
            touches.push_back({0, static_cast<std::uint32_t>(i + 1), body.ground_row * row + k,
                               false, true, true, false});
        }
    }
}

void WorldState::gather_groups(const SpareThreads& threads) {
    gather_motions(threads);
    grouper_.clear(memory_.awake.size());
    grouper_.gather(threads, memory_.pairs.size(),
                    [this](const Share& share, std::vector<Touch>& touches) {
                        look_at_pairs(share, touches);
                    });
    grouper_.gather(threads, memory_.awake.size(),
                    [this](const Share& share, std::vector<Touch>& touches) {
                        look_at_ground(share, touches);
                    });
    grouper_.finish(is_free_);
    is_solved_.assign(memory_.awake.size() + 1, 0);
    for (const auto& group : grouper_.touching()) {
        for (auto i = group.first_member; i < group.last_member; ++i) {
            is_solved_[grouper_.members()[i]] = 1;
        }
    }
}

void WorldState::share_out_groups(std::size_t together_above) {
    small_groups_.clear();
    large_groups_.clear();
    for (const auto& group : grouper_.touching()) {
        const bool is_large = group.last_touch - group.first_touch > together_above;
        (is_large ? large_groups_ : small_groups_).push_back(group);
    }
}

GroupJob WorldState::group_job(const Group& group) {
    const auto count = group.last_touch - group.first_touch;
    touch_order_.sort(grouper_.touches().subspan(group.first_touch, count), motions_.size());
    return {motions_,
            masses_,
            memory_.manifolds.all(),
            memory_.ground_manifolds.all(),
            touch_order_.members(),
            touch_order_.touches(),
            touch_order_.phases(),
            settings_.step_seconds,
            settings_.parts_per_step,
            settings_.bounce_speed,
            group_solver_};
}

SolverJob WorldState::solver_job() {
    return {motions_,
            masses_,
            memory_.manifolds.all(),
            memory_.ground_manifolds.all(),
            grouper_.touches(),
            grouper_.members(),
            small_groups_,
            settings_.step_seconds,
            settings_.parts_per_step,
            settings_.bounce_speed};
}

MovementJob WorldState::movement_job() {
    auto& table = memory_.table;
    return {memory_.awake, motions_,     is_solved_,    table.bodies,           table.gains,
            table.stands,  table.flights, settings_.step_seconds, settings_.still_speed,
            settings_.creep_speed, settings_.creep_times_later};
}

}  // namespace vw::physics
