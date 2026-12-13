#include <VWServer/Travel/TravelDesk.hpp>

#include <VWServer/Travel/OpenView.hpp>
#include <VWServer/Travel/StandingPlace.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>

namespace vw::server {
namespace {

using packets::TravelResult;

/// Next to a life-size person, close enough to talk and just far enough to have room.
constexpr float kBesideMetres = 1.05F * StandingPlace::kRoomMetres;

/// `metres` away from `person`, on the side that `from` is on.
wire::WorldPosition beside(const wire::WorldPosition& person, const wire::WorldPosition& from,
                           float metres) {
    const auto way = offset_between(person, from);
    const auto distance = length({way.x(), 0.0F, way.z()});
    return distance > 0.0F ? moved_by(person, {way.x() * metres / distance, 0.0F,
                                               way.z() * metres / distance})
                           : moved_by(person, {metres, 0.0F, 0.0F});
}

}  // namespace

bool TravelDesk::can_answer(const PlayerSession& traveller,
                            const packets::VWTravelRequestPacket& request,
                            const SessionTable& sessions, const LandStore& land,
                            const TravelPermits& permits, TimePoint now) const {
    if (now < traveller.may_travel_at()) {
        return true;
    }
    const auto goal = goal_of(traveller, request, sessions, permits);
    return !goal || StandingPlace::is_known(land, *goal, traveller, StandingPlace::kFewSteps);
}

packets::VWTravelAnswerPacket TravelDesk::answer(PlayerSession& traveller,
                                                 const packets::VWTravelRequestPacket& request,
                                                 SessionTable& sessions, LandStore& land,
                                                 const TravelPermits& permits,
                                                 TimePoint now) const {
    // Comes first, as looking for a place takes the server time.
    if (now < traveller.may_travel_at()) {
        return reply(request, traveller, TravelResult::TooSoon);
    }
    traveller.wait_to_travel_until(now + rules_.time_between_refused_travels);

    const auto goal = goal_of(traveller, request, sessions, permits);
    if (!goal) {
        return reply(request, traveller, TravelResult::PersonNotHere);
    }
    const auto place = StandingPlace{land, sessions.crowd(), permits.may_enter}.near(
        *goal, traveller, StandingPlace::kFewSteps);
    if (!place) {
        return reply(request, traveller, permits.may_enter(*goal) ? TravelResult::NowhereToStand
                                                                  : TravelResult::NotAllowed);
    }
    traveller.put_at(*place, request.last_sequence(), now);
    sessions.has_moved(traveller);
    traveller.wait_to_travel_until(now + rules_.time_between_travels);
    return reply(request, traveller, TravelResult::Granted);
}

packets::VWWelcomePacket TravelDesk::let_in(PlayerSession& newcomer,
                                            const std::optional<KeptPlaces::Place>& kept,
                                            SessionTable& sessions, LandStore& land,
                                            const StandingPlace::MayEnter& may_enter,
                                            TimePoint now) const {
    put_out(newcomer, kept ? std::optional{kept->position} : std::nullopt, sessions, land,
            may_enter, now);
    newcomer.face(kept ? kept->yaw : OpenView{land, sessions.crowd()}.from(newcomer));
    const auto& avatar = newcomer.avatar();
    return packets::VWWelcomePacket{newcomer.player(), rules_.tick_rate_hz, avatar.position(),
                                    newcomer.person(), avatar.yaw()};
}

void TravelDesk::put_out(PlayerSession& who, const std::optional<wire::WorldPosition>& way_out,
                         SessionTable& sessions, LandStore& land,
                         const StandingPlace::MayEnter& may_enter, TimePoint now) const {
    const auto place = StandingPlace{land, sessions.crowd(), may_enter}.near(
        way_out.value_or(rules_.spawn), who, StandingPlace::kCrowdMetres);
    who.put_at(place.value_or(rules_.spawn), who.avatar().sequence(), now);
    sessions.has_moved(who);
}

std::optional<wire::WorldPosition> TravelDesk::goal_of(
    const PlayerSession& traveller, const packets::VWTravelRequestPacket& request,
    const SessionTable& sessions, const TravelPermits& permits) const {
    if (!request.person()) {
        return request.place();
    }
    const auto found = std::ranges::find_if(sessions, [&](const auto& entry) {
        return entry.second.player() == *request.person();
    });
    if (found == sessions.end() || found->second.player() == traveller.player()) {
        return std::nullopt;
    }
    const auto& mine = traveller.avatar();
    const auto& theirs = found->second.avatar();
    // Nobody is found by trying numbers, only where one could see them anyway.
    if (length(offset_between(mine.position(), theirs.position())) >
            rules_.view_distance_metres &&
        !permits.may_visit(found->second)) {
        return std::nullopt;
    }
    return beside(theirs.position(), mine.position(),
                  kBesideMetres * std::max(mine.scale(), theirs.scale()));
}

bool TravelDesk::may_enter(const PlayerSession&, const wire::WorldPosition&) {
    // Players have no PersonId yet, and nobody owns land. Until then all land is open.
    return true;
}

}  // namespace vw::server
