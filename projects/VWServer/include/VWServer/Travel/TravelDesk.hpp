#pragma once

#include <VWServer/Land/LandStore.hpp>
#include <VWServer/Presence/KeptPlaces.hpp>
#include <VWServer/Travel/StandingPlace.hpp>
#include <VWServer/Travel/TravelPermits.hpp>
#include <VWServer/World/SessionTable.hpp>
#include <VWServer/World/WorldRules.hpp>
#include <VWShared/Packets/Movement/VWTravelAnswerPacket.hpp>
#include <VWShared/Packets/Movement/VWTravelRequestPacket.hpp>
#include <VWShared/Packets/Session/VWWelcomePacket.hpp>

#include <optional>

namespace vw::server {

/// Decides whether players may go somewhere far at once, and where they end up. There is
/// no other way to get around the speed limit.
class TravelDesk {
public:
    explicit TravelDesk(const WorldRules& rules) : rules_(rules) {}

    /// False while the land where they want to go is being worked out. Ask for the answer
    /// later then.
    [[nodiscard]] bool can_answer(const PlayerSession& traveller,
                                  const packets::VWTravelRequestPacket& request,
                                  const SessionTable& sessions, const LandStore& land,
                                  const TravelPermits& permits, TimePoint now) const;

    /// Moves the player when the answer is yes.
    [[nodiscard]] packets::VWTravelAnswerPacket answer(
        PlayerSession& traveller, const packets::VWTravelRequestPacket& request,
        SessionTable& sessions, LandStore& land, const TravelPermits& permits,
        TimePoint now) const;

    /// What to tell the player, who stands where they are to be by now.
    [[nodiscard]] static packets::VWTravelAnswerPacket reply(
        const packets::VWTravelRequestPacket& request, const PlayerSession& traveller,
        packets::TravelResult result) {
        return {request.request(), result, traveller.avatar().position()};
    }

    /// Gives a newcomer a place of their own near the spawn, with an open view, or near
    /// the place that was `kept` for them.
    [[nodiscard]] packets::VWWelcomePacket let_in(PlayerSession& newcomer,
                                                  const std::optional<KeptPlaces::Place>& kept,
                                                  SessionTable& sessions, LandStore& land,
                                                  const StandingPlace::MayEnter& may_enter,
                                                  TimePoint now) const;

    /// Brings someone to the nearest place from `way_out` where they can stand, or else to
    /// the spawn.
    void put_out(PlayerSession& who, const std::optional<wire::WorldPosition>& way_out,
                 SessionTable& sessions, LandStore& land,
                 const StandingPlace::MayEnter& may_enter, TimePoint now) const;

private:
    /// Where the player asks to be. Empty when the person is not here.
    [[nodiscard]] std::optional<wire::WorldPosition> goal_of(
        const PlayerSession& traveller, const packets::VWTravelRequestPacket& request,
        const SessionTable& sessions, const TravelPermits& permits) const;

    /// The one place to ask the land whether this player may enter, bans included.
    [[nodiscard]] static bool may_enter(const PlayerSession& traveller,
                                        const wire::WorldPosition& place);

    WorldRules rules_;
};

}  // namespace vw::server
