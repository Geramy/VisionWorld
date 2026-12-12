#include <VWClientCore/World/OwnMovement.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace vw::client {

wire::Move OwnMovement::move_by(const wire::Vec3& offset, float seconds,
                                std::uint32_t client_time_ms, std::optional<float> yaw) {
    position_ = moved_by(position_, offset);
    if (yaw) {
        yaw_ = *yaw;
    } else if (offset.x() != 0.0F || offset.z() != 0.0F) {
        yaw_ = std::atan2(-offset.x(), -offset.z());
    }
    const auto per_second = seconds > 0.0F ? 1.0F / seconds : 0.0F;
    const wire::Vec3 velocity{offset.x() * per_second, offset.y() * per_second,
                              offset.z() * per_second};
    return {++sequence_, client_time_ms, position_, velocity, yaw_};
}

bool OwnMovement::reconcile(const wire::AvatarState& from_server) {
    // The differences stay correct when the counter wraps around.
    const auto unconfirmed =
        std::min(sequence_ - from_server.sequence(), sequence_ - corrected_at_);
    const auto is_news = from_server.sequence() != std::exchange(confirmed_, from_server.sequence());
    pictures_without_news_ = is_news ? 0 : pictures_without_news_ + 1;
    if (unconfirmed <= kMaxUnconfirmedMoves || pictures_without_news_ < kMaxPicturesWithoutNews) {
        return false;
    }
    put_at(from_server.position());
    return true;
}

void OwnMovement::put_at(const wire::WorldPosition& position) {
    position_ = position;
    corrected_at_ = sequence_;
    pictures_without_news_ = 0;
}

}  // namespace vw::client
