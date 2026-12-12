#include <VWServer/Interest/AvatarUpdates.hpp>

#include <VWShared/Packets/Core/FrameLimits.hpp>

namespace vw::server {

std::size_t AvatarUpdates::avatars_within(std::size_t bytes) {
    using packets::VWAvatarsPacket;
    constexpr auto kOverhead = packets::kDatagramTicketBytes + 1 + sizeof(wire::AvatarsHeader);
    constexpr auto kFullDatagram =
        kOverhead + VWAvatarsPacket::kMaxAvatars * sizeof(wire::AvatarState);
    const auto rest = bytes % kFullDatagram;
    const auto in_rest = rest > kOverhead ? (rest - kOverhead) / sizeof(wire::AvatarState) : 0;
    return std::max<std::size_t>(1, bytes / kFullDatagram * VWAvatarsPacket::kMaxAvatars + in_rest);
}

AvatarSchedule& AvatarUpdates::schedule_of(const PlayerSession& viewer) {
    if (viewer.slot() >= schedules_.size()) {
        schedules_.resize(viewer.slot() + 1, AvatarSchedule{view_distance_});
    }
    return schedules_[viewer.slot()];
}

}  // namespace vw::server
