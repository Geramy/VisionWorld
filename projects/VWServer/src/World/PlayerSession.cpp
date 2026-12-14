#include <VWServer/World/PlayerSession.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <utility>

namespace vw::server {

PlayerSession::PlayerSession(PlayerId player, PeerId peer, std::string display_name,
                             const wire::WorldPosition& spawn, TimePoint now,
                             std::size_t slot, PlayerId creator)
    : player_(player),
      creator_(creator),
      peer_(peer),
      slot_(slot),
      display_name_(std::move(display_name)),
      avatar_(static_cast<std::uint64_t>(player), 0, spawn, {}, 0.0F, 1.0F),
      last_moved_at_(now),
      footing_{height_of(spawn), std::nullopt},
      came_from_(spawn),
      last_heard_at_(now) {}

bool PlayerSession::is_newer(std::uint32_t sequence) const {
    // The subtraction stays correct when the counter wraps around.
    return static_cast<std::int32_t>(sequence - avatar_.sequence()) > 0;
}

void PlayerSession::accept(const wire::Move& move, TimePoint now, float travel_budget) {
    avatar_ = {avatar_.player_id(), move.sequence(), move.position(),
               move.velocity(),     move.yaw(),      avatar_.scale()};
    last_moved_at_ = now;
    travel_budget_ = travel_budget;
}

void PlayerSession::put_at(const wire::WorldPosition& position, std::uint32_t sequence,
                           TimePoint now) {
    avatar_ = {avatar_.player_id(), is_newer(sequence) ? sequence : avatar_.sequence(),
               position,            wire::Vec3{},
               avatar_.yaw(),       avatar_.scale()};
    last_moved_at_ = now;
    travel_budget_ = 0.0F;
    footing_ = {height_of(position), std::nullopt};
    came_from_ = position;
}

void PlayerSession::face(float yaw) {
    avatar_ = {avatar_.player_id(), avatar_.sequence(), avatar_.position(),
               avatar_.velocity(),  yaw,                avatar_.scale()};
}

}  // namespace vw::server
