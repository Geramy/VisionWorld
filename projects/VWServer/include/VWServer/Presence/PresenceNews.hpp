#pragma once

#include <VWServer/Interest/InterestGrid.hpp>
#include <VWServer/Presence/PresenceView.hpp>
#include <VWServer/World/SessionTable.hpp>
#include <VWServer/World/WorldRules.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Looks/VWPlayerLookPacket.hpp>
#include <VWShared/Packets/Movement/VWAvatarsPacket.hpp>
#include <VWShared/Packets/Session/VWPlayerJoinedPacket.hpp>
#include <VWShared/Packets/Session/VWPlayerLeftPacket.hpp>

#include <cstddef>
#include <span>
#include <vector>

namespace vw::server {

/// Tells players who is near them. It compares who is there with what each was told,
/// so however often others come and go, nobody gets more than they can take.
class PresenceNews {
public:
    /// Each player's turn comes once in this many steps of the world.
    static constexpr std::size_t kStepsBetweenTurns = 4;
    static constexpr std::size_t kMaxChangesPerTurn = 16;
    /// Nothing is added while this much waits for a player. Far below what makes the
    /// transport drop them, and above what land leaves waiting.
    static constexpr std::size_t kMaxWaitingBytes = std::size_t{64} * 1024;

    explicit PresenceNews(const WorldRules& rules) : view_distance_(rules.view_distance_metres) {}

    /// One step. The grid must hold the same sessions.
    template <typename Transport>
    void tell(net::ITransport<Transport>& transport, const InterestGrid& grid,
              const SessionTable& sessions) {
        sort_by_slot(sessions);
        ++step_;
        for (const auto& group : grid.groups()) {
            const auto around = grid.around(group.cell, packets::VWAvatarsPacket::kMaxInView + 1);
            for (const auto* viewer : group.members) {
                if (!viewer->is_companion() && (viewer->slot() + step_) % kStepsBetweenTurns == 0 &&
                    transport.unsent_bytes(viewer->peer()) < kMaxWaitingBytes) {
                    tell_one(transport, *viewer, around);
                }
            }
        }
    }

private:
    template <typename Transport>
    void tell_one(net::ITransport<Transport>& transport, const PlayerSession& viewer,
                  std::span<const PlayerSession* const> around) {
        for (const auto& change :
             views_[viewer.slot()].update(viewer, around, by_slot_, kMaxChangesPerTurn)) {
            if (change.arrived == nullptr) {
                transport.send(viewer.peer(), packets::VWPlayerLeftPacket{change.player});
                continue;
            }
            if (!change.was_known) {
                const auto creator = change.arrived->creator();
                const auto companion = creator == PlayerId{} ? CompanionRole::None
                    : creator == viewer.player() ? CompanionRole::Own : CompanionRole::Other;
                transport.send(viewer.peer(), packets::VWPlayerJoinedPacket{
                                                  change.player, change.arrived->display_name(),
                                                  change.arrived->person(), companion});
            }
            if (change.was_known || change.arrived->look() != nullptr) {
                transport.send(viewer.peer(), packets::VWPlayerLookPacket{
                                                  change.player, change.arrived->look()});
            }
        }
    }

    void sort_by_slot(const SessionTable& sessions);

    float view_distance_;
    std::size_t step_ = 0;
    std::vector<const PlayerSession*> by_slot_;
    /// By the slot of the viewer.
    std::vector<PresenceView> views_;
};

}  // namespace vw::server
