#include <VWClientCore/World/AvatarMotion.hpp>

#include <VWClientCore/Body/BodyMath.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

/// Seconds to cover most of the way to a new direction or speed.
constexpr float kTurnSeconds = 0.10F;
constexpr float kSpeedSeconds = 0.15F;

/// Two steps. People lengthen their steps as they go faster.
float stride_metres(float metres_per_second) {
    return 0.8F + 0.45F * metres_per_second;
}

avatar::Vector3 vector_of(const wire::Vec3& v) {
    return {v.x(), v.y(), v.z()};
}

}  // namespace

void AvatarMotion::add(const AvatarSnapshot& snapshot) {
    if (visit_ != snapshot.visit) {
        start_again(snapshot);
    }
    if (snapshot.tick_rate_hz > 0) {
        lag_.add(now_ - seconds_at(snapshot.server_tick), now_);
        meet(snapshot);
        for (const auto& sighting : snapshot.sightings) {
            hear(sighting);
        }
    }
}

void AvatarMotion::advance(float seconds) {
    now_ += seconds;
    poses_.clear();
    for (auto& [player, person] : people_) {
        if (person.motion.is_empty()) {
            continue;
        }
        person.motion.advance(seconds, server_now());
        const auto place = person.motion.place();
        auto& pose = poses_.emplace_back(AvatarPose{.player = player,
                                                    .offset = {place.x, place.y, place.z},
                                                    .yaw = person.motion.yaw(),
                                                    .scale = person.motion.scale(),
                                                    .name = person.name,
                                                    .look = person.look,
                                                    .is_blocked = person.is_blocked});
        if (person.last_pose && seconds > 0.0F && pose.scale > 0.0F) {
            walk(pose, *person.last_pose, seconds);
        }
        person.last_pose = pose;
    }
}

void AvatarMotion::start_again(const AvatarSnapshot& snapshot) {
    visit_ = snapshot.visit;
    first_tick_ = snapshot.server_tick;
    tick_rate_hz_ = snapshot.tick_rate_hz;
    origin_ = snapshot.origin;
    now_ = 0.0;
    lag_ = {};
    people_.clear();
}

void AvatarMotion::meet(const AvatarSnapshot& snapshot) {
    std::erase_if(people_, [&](const auto& entry) {
        return std::ranges::find(snapshot.avatars, static_cast<std::uint64_t>(entry.first),
                                 &wire::AvatarState::player_id) == snapshot.avatars.end();
    });
    for (std::size_t i = 0; i < snapshot.avatars.size(); ++i) {
        const PlayerId player{snapshot.avatars[i].player_id()};
        auto& person = people_[player];
        person.name = i < snapshot.names.size() ? snapshot.names[i] : std::string{};
        person.is_blocked = snapshot.blocked.contains(player);
        person.look = i < snapshot.looks.size() ? snapshot.looks[i] : nullptr;
    }
}

void AvatarMotion::hear(const Sighting& sighting) {
    const auto& avatar = sighting.avatar;
    const auto person = people_.find(PlayerId{avatar.player_id()});
    if (person == people_.end()) {
        return;
    }
    person->second.motion.hear({.at = seconds_at(sighting.tick),
                                .place = vector_of(offset_between(origin_, avatar.position())),
                                .velocity = vector_of(avatar.velocity()),
                                .yaw = avatar.yaw(),
                                .scale = avatar.scale(),
                                .sequence = avatar.sequence()},
                               server_now());
}

void AvatarMotion::walk(AvatarPose& pose, const AvatarPose& last, float seconds) {
    const auto metres =
        std::hypot(pose.offset.x() - last.offset.x(), pose.offset.z() - last.offset.z()) / pose.scale;
    pose.yaw = last.yaw + body::shortest_turn(last.yaw, pose.yaw) * body::share_of_way(seconds, kTurnSeconds);
    pose.metres_per_second = std::lerp(last.metres_per_second, metres / seconds,
                                       body::share_of_way(seconds, kSpeedSeconds));
    pose.stride = std::remainder(
        last.stride + body::kFullTurn * metres / stride_metres(pose.metres_per_second), body::kFullTurn);
}

/// The difference stays correct when the counter wraps around.
double AvatarMotion::seconds_at(std::uint32_t tick) const {
    return static_cast<double>(static_cast<std::int32_t>(tick - first_tick_)) / tick_rate_hz_;
}

}  // namespace vw::client
