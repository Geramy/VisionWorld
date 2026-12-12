#include <VWServer/World/MoveValidator.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>

namespace vw::server {

bool MoveValidator::allows(const PlayerSession& session, const wire::Move& move,
                           TimePoint now) const {
    if (!session.is_newer(move.sequence())) {
        return false;
    }

    const Duration credited = std::min<Duration>(now - session.last_moved_at(), kMaxCreditedTime);
    const auto seconds = std::chrono::duration<float>(credited).count();
    const auto scale = session.avatar().scale();
    const auto allowed = (rules_.max_speed_mps * seconds + rules_.move_slack_metres) * scale;
    const auto distance = length(offset_between(session.avatar().position(), move.position()));
    return distance <= allowed && length(move.velocity()) <= rules_.max_speed_mps * scale;
}

}  // namespace vw::server
