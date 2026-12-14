#include <VWServer/Interest/PoseUpdates.hpp>

#include <VWShared/Avatar/CoarsePoseWire.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <array>

namespace vw::server {
namespace {

static_assert(PoseUpdates::kMaxPerTick <= packets::VWPosesPacket::kMaxPoses);

/// Nobody learns how someone held themselves longer ago than this.
constexpr std::uint32_t kOldTicks = avatar::CoarsePoseWire::kMostAge;

/// Who is further away than one of these has a slower pace.
constexpr std::array kPaceMetres{8.0F, 20.0F};
/// How many ticks may pass between two poses, when there is room for all.
constexpr std::array kPaceTicks{3.0F, 5.0F, 10.0F};

const auto kRings = InterestGrid::rings_for(PoseUpdates::kViewMetres);

}  // namespace

void PoseUpdates::hear(const PlayerSession& from, const avatar::TrackedBody& body, std::uint32_t tick) {
    if (from.slot() >= held_.size()) {
        held_.resize(from.slot() + 1);
    }
    if (!holds(from) || tick - held_[from.slot()].heard > kOldTicks) {
        new_speakers_.emplace_back(from.slot(), from.player());
    }
    // Not written in this tick, so that it is when it is first sent.
    held_[from.slot()] = {.player = from.player(), .heard = tick, .written = tick - 1, .body = body, .pose = {}};
    last_heard_ = tick;
    has_heard_ = true;
}

bool PoseUpdates::has_any(std::uint32_t tick) const {
    return has_heard_ && tick - last_heard_ <= kOldTicks;
}

void PoseUpdates::forget_old(std::uint32_t tick) {
    for (auto& held : held_) {
        if (tick - held.heard > kOldTicks) {
            held = {};
        }
    }
}

void PoseUpdates::bring_in(const InterestGrid& grid, const InterestGrid::Group& group) {
    const auto is_near = [&](const PlayerSession& session) {
        return grid.cell_of(session).rings_to(group.cell) <= kRings;
    };
    std::vector<const PlayerSession*> newcomers;
    for (const auto* arrival : grid.arrivals()) {
        if (holds(*arrival) && is_near(*arrival)) {
            newcomers.push_back(arrival);
        }
    }
    for (const auto& [slot, player] : new_speakers_) {
        const auto* speaker = grid.find(slot, player);
        if (speaker != nullptr && is_near(*speaker)) {
            newcomers.push_back(speaker);
        }
    }
    std::vector<const PlayerSession*> all;
    for (const auto* viewer : group.members) {
        if (viewer->is_companion()) {
            continue;
        }
        if (viewer->slot() >= listeners_.size()) {
            listeners_.resize(viewer->slot() + 1);
        }
        auto& listener = listeners_[viewer->slot()];
        const auto is_new = listener.player != viewer->player() || grid.has_jumped(*viewer);
        if (is_new) {
            listener = {viewer->player(), Turns<kPaces>{kPaceTicks}};
        }
        if (all.empty() && (is_new || grid.has_arrived(*viewer))) {
            all = grid.within(group.cell, kRings);
            std::erase_if(all, [&](const auto* session) { return !holds(*session); });
        }
        for (const auto* from : is_new || grid.has_arrived(*viewer) ? all : newcomers) {
            if (from == viewer) {
                continue;
            }
            if (grid.has_jumped(*from)) {
                listener.turns.hurry(from->player());
            }
            listener.turns.add(from->slot(), from->player());
        }
    }
}

std::vector<wire::CoarsePose> PoseUpdates::choose(const InterestGrid& grid, const PlayerSession& viewer,
                                                  const land::People& people, std::uint32_t tick) {
    using Next = Turns<kPaces>::Next;
    std::vector<wire::CoarsePose> poses;
    poses.reserve(kMaxPerTick);
    listeners_[viewer.slot()].turns.go(tick, kMaxPerTick, [&](const TurnQueue::Entry& entry) -> Next {
        const auto* from = grid.find(entry.slot, entry.player);
        if (from == nullptr || !holds(*from) || tick - held_[entry.slot].heard > kOldTicks ||
            grid.cell_of(*from).rings_to(grid.cell_of(viewer)) > kRings) {
            return {Next::What::Gone};
        }
        auto& held = held_[entry.slot];
        if (entry.last != 0 && static_cast<std::int32_t>(held.heard - entry.last) < 0) {
            return {Next::What::Waits};
        }
        const auto distance = metres_between(viewer.avatar().position(), from->avatar().position());
        if (distance > kViewMetres || people.has_blocked(viewer.person(), from->person()) ||
            people.has_blocked(from->person(), viewer.person())) {
            return {Next::What::Again, kPaces - 1, false};
        }
        poses.push_back(written(held, tick));
        return {Next::What::Again, static_cast<std::size_t>(std::ranges::count_if(
                                       kPaceMetres, [&](float metres) { return distance > metres; }))};
    });
    return poses;
}

const wire::CoarsePose& PoseUpdates::written(Held& held, std::uint32_t tick) {
    if (held.written != tick) {
        held.pose = avatar::CoarsePoseWire::write(held.player, tick - held.heard, held.body);
        held.written = tick;
    }
    return held.pose;
}

}  // namespace vw::server
