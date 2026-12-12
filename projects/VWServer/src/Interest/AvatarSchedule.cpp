#include <VWServer/Interest/AvatarSchedule.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Packets/Movement/VWAvatarsPacket.hpp>

#include <algorithm>
#include <limits>

namespace vw::server {
namespace {

using packets::VWAvatarsPacket;

constexpr float squared(float value) {
    return value * value;
}

/// How many ticks may pass between two updates, when there is room for all.
float wanted_ticks(float distance_squared) {
    if (distance_squared <= squared(16.0F)) {
        return 1.0F;
    }
    if (distance_squared <= squared(32.0F)) {
        return 2.0F;
    }
    return distance_squared <= squared(64.0F) ? 4.0F : 8.0F;
}

/// 1 when an update is due. Anyone who has waited as long as allowed goes first.
float urgency_of(std::uint32_t ticks_waited, float distance_squared) {
    constexpr auto kGoesFirst = 1'000.0F;
    const auto share = static_cast<float>(ticks_waited) / wanted_ticks(distance_squared);
    return ticks_waited >= VWAvatarsPacket::kMaxTicksBetweenUpdates ? share + kGoesFirst : share;
}

}  // namespace

std::vector<wire::AvatarState> AvatarSchedule::choose(
    const PlayerSession& viewer, std::span<const PlayerSession* const> around, std::uint32_t tick,
    std::size_t limit) {
    remember_owner(viewer);
    find_in_view(viewer, around);
    keep_those_due(tick, limit - 1);

    std::vector<wire::AvatarState> avatars{viewer.avatar()};
    avatars.reserve(candidates_.size() + 1);
    for (const auto& candidate : candidates_) {
        last_sent_[candidate.session->slot()] = tick;
        avatars.push_back(candidate.session->avatar());
    }
    return avatars;
}

void AvatarSchedule::remember_owner(const PlayerSession& viewer) {
    if (owner_ != viewer.player()) {
        owner_ = viewer.player();
        last_sent_.clear();
    }
}

std::uint32_t AvatarSchedule::ticks_since_sent(const PlayerSession& session, std::uint32_t tick) {
    if (session.slot() >= last_sent_.size()) {
        last_sent_.resize(session.slot() + 1);
    }
    const auto last = last_sent_[session.slot()];
    return last == 0 ? std::numeric_limits<std::uint32_t>::max() : tick - last;
}

void AvatarSchedule::find_in_view(const PlayerSession& viewer,
                                  std::span<const PlayerSession* const> around) {
    candidates_.clear();
    for (const auto* session : around) {
        const auto offset = offset_between(viewer.avatar().position(), session->avatar().position());
        const auto distance_squared = squared(offset.x()) + squared(offset.y()) + squared(offset.z());
        if (session != &viewer && distance_squared <= squared(view_distance_)) {
            candidates_.push_back({distance_squared, 0.0F, session});
        }
    }
    if (candidates_.size() > VWAvatarsPacket::kMaxInView) {
        const auto last = candidates_.begin() + VWAvatarsPacket::kMaxInView;
        std::ranges::nth_element(candidates_, last, {}, &Candidate::distance_squared);
        candidates_.erase(last, candidates_.end());
    }
}

void AvatarSchedule::keep_those_due(std::uint32_t tick, std::size_t limit) {
    for (auto& candidate : candidates_) {
        candidate.urgency = urgency_of(ticks_since_sent(*candidate.session, tick),
                                       candidate.distance_squared);
    }
    std::erase_if(candidates_, [](const Candidate& candidate) { return candidate.urgency < 1.0F; });
    if (candidates_.size() > limit) {
        const auto last = candidates_.begin() + static_cast<std::ptrdiff_t>(limit);
        std::ranges::nth_element(candidates_, last, std::ranges::greater{}, &Candidate::urgency);
        candidates_.erase(last, candidates_.end());
    }
}

}  // namespace vw::server
