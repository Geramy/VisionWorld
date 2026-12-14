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

void AvatarUpdates::renew(const InterestGrid::Group& group, std::uint32_t tick) {
    using packets::VWAvatarsPacket;
    const auto is_crowded = group.count_around > VWAvatarsPacket::kMaxInView + 1;
    std::vector<const PlayerSession*> arrivals;
    std::vector<const PlayerSession*> in_a_hurry;
    for (const auto* arrival : grid_.arrivals()) {
        if (grid_.is_around(group.cell, grid_.cell_of(*arrival))) {
            arrivals.push_back(arrival);
            if (grid_.has_jumped(*arrival)) {
                in_a_hurry.push_back(arrival);
            }
        }
    }
    for (const auto* starter : starters_) {
        if (grid_.is_around(group.cell, grid_.cell_of(*starter))) {
            in_a_hurry.push_back(starter);
        }
    }
    std::vector<const PlayerSession*> around;
    for (const auto* viewer : group.members) {
        if (viewer->is_companion()) {
            continue;
        }
        if (viewer->slot() >= schedules_.size()) {
            schedules_.resize(viewer->slot() + 1, AvatarSchedule{view_distance_});
        }
        auto& schedule = schedules_[viewer->slot()];
        if (grid_.has_jumped(*viewer)) {
            schedule.start_again();
        }
        for (const auto* other : in_a_hurry) {
            schedule.hurry(*other);
        }
        const auto is_their_tick = (tick + viewer->slot()) % kTicksBetweenLooks == 0;
        if (!schedule.belongs_to(*viewer) || grid_.has_arrived(*viewer) || (is_crowded && is_their_tick) ||
            (!is_crowded && schedule.leaves_out_some())) {
            if (around.empty()) {
                around = grid_.around(group.cell, VWAvatarsPacket::kMaxInView + 1);
            }
            schedule.renew(*viewer, around);
        } else if (!is_crowded) {
            for (const auto* arrival : arrivals) {
                if (arrival != viewer) {
                    schedule.add(*arrival);
                }
            }
        }
    }
}

}  // namespace vw::server
