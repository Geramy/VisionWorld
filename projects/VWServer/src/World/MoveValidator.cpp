#include <VWServer/World/MoveValidator.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <chrono>

namespace vw::server {

std::optional<float> MoveValidator::budget_after(const PlayerSession& session,
                                                 const wire::Move& move, TimePoint now) const {
    const auto scale = session.avatar().scale();
    const auto speed = rules_.max_speed_mps * scale;
    if (!session.is_newer(move.sequence()) || !(length(move.velocity()) <= speed) ||
        !rules_.runs(move.position())) {
        return std::nullopt;
    }

    const auto slack = rules_.move_slack_metres * scale;
    const auto seconds = std::chrono::duration<float>(now - session.last_moved_at()).count();
    const auto budget =
        std::min(session.travel_budget() + speed * seconds, speed * kMaxSavedSeconds + slack);
    const auto distance = length(offset_between(session.avatar().position(), move.position()));
    return distance <= budget ? std::optional{budget - distance} : std::nullopt;
}

}  // namespace vw::server
