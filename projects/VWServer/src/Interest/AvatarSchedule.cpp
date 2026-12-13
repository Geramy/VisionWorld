#include <VWServer/Interest/AvatarSchedule.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Packets/Movement/VWAvatarsPacket.hpp>

#include <algorithm>
#include <array>

namespace vw::server {
namespace {

using packets::VWAvatarsPacket;

constexpr float squared(float value) {
    return value * value;
}

/// Who is further away than one of these has a slower pace.
constexpr std::array kPaceMetres{16.0F, 32.0F, 64.0F};
/// How many ticks may pass between two updates, when there is room for all. The last is for
/// those who stand still: an app forgets them only after it lost six datagrams in a row.
constexpr std::array kPaceTicks{1.0F, 2.0F, 4.0F, 8.0F, 10.0F};
constexpr std::size_t kFarPace = 3;
constexpr std::size_t kStillPace = 4;

std::size_t pace_of(float distance_squared) {
    std::size_t pace = 0;
    while (pace < kPaceMetres.size() && distance_squared > squared(kPaceMetres[pace])) {
        ++pace;
    }
    return pace;
}

float distance_squared(const PlayerSession& a, const PlayerSession& b) {
    return squared(metres_between(a.avatar().position(), b.avatar().position()));
}

}  // namespace

AvatarSchedule::AvatarSchedule(float view_distance_metres)
    : view_distance_squared_(squared(view_distance_metres)),
      turns_(kPaceTicks, VWAvatarsPacket::kMaxTicksBetweenUpdates) {}

void AvatarSchedule::renew(const PlayerSession& viewer, std::span<const PlayerSession* const> around) {
    if (!belongs_to(viewer)) {
        owner_ = viewer.player();
        turns_ = Turns<kPaces>{kPaceTicks, VWAvatarsPacket::kMaxTicksBetweenUpdates};
    }
    nearest_.clear();
    if (around.size() <= VWAvatarsPacket::kMaxInView + 1) {
        for (const auto* session : around) {
            if (session != &viewer) {
                add(*session);
            }
        }
        return;
    }
    std::vector<Near> near;
    near.reserve(around.size());
    for (const auto* session : around) {
        const auto distance = distance_squared(viewer, *session);
        if (session != &viewer && distance <= view_distance_squared_) {
            near.push_back({distance, session});
        }
    }
    if (near.size() > VWAvatarsPacket::kMaxInView) {
        const auto last = near.begin() + VWAvatarsPacket::kMaxInView;
        std::ranges::nth_element(near, last, {}, &Near::distance_squared);
        near.erase(last, near.end());
    }
    // Never empty, as that would mean all.
    nearest_.resize(viewer.slot() + 1);
    for (const auto& [distance, session] : near) {
        nearest_.resize(std::max(nearest_.size(), session->slot() + 1));
        nearest_[session->slot()] = true;
        add(*session);
    }
}

std::vector<wire::AvatarState> AvatarSchedule::choose(const PlayerSession& viewer, const InterestGrid& grid,
                                                      const Stillness& stillness, std::uint32_t tick,
                                                      std::size_t limit) {
    using Next = Turns<kPaces>::Next;
    std::vector<wire::AvatarState> avatars;
    avatars.reserve(limit);
    avatars.push_back(viewer.avatar());
    turns_.go(tick, limit - 1, [&](const TurnQueue::Entry& entry) -> Next {
        const auto* other = grid.find(entry.slot, entry.player);
        if (other == nullptr || !is_among_nearest(entry.slot) ||
            !grid.is_around(grid.cell_of(viewer), grid.cell_of(*other))) {
            return {Next::What::Gone};
        }
        const auto distance = distance_squared(viewer, *other);
        if (distance > view_distance_squared_) {
            return {Next::What::Again, kFarPace, false};
        }
        avatars.push_back(stillness.told(entry.slot));
        return {Next::What::Again, stillness.is_still(entry.slot) ? kStillPace : pace_of(distance)};
    });
    return avatars;
}

}  // namespace vw::server
