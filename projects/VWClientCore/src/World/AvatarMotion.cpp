#include <VWClientCore/World/AvatarMotion.hpp>

#include <VWClientCore/Body/BodyMath.hpp>
#include <VWClientCore/Body/BodyPlace.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

/// Seconds to cover most of the way to a new direction or speed.
constexpr float kTurnSeconds = 0.10F;
constexpr float kSpeedSeconds = 0.15F;
/// Seconds to come from the pose of a head alone to a real one, and back.
constexpr float kHoldSeconds = 0.4F;

/// Two steps. People lengthen their steps as they go faster.
float stride_metres(float metres_per_second) {
    return 0.8F + 0.45F * metres_per_second;
}

avatar::Vector3 vector_of(const wire::Vec3& v) {
    return {v.x(), v.y(), v.z()};
}

wire::Vec3 wire_of(const avatar::Vector3& v) {
    return {v.x, v.y, v.z};
}

}  // namespace

void AvatarMotion::add(const AvatarSnapshot& snapshot, const Scene& scene) {
    if (visit_ != snapshot.visit) {
        start_again(snapshot, scene);
    }
    if (snapshot.tick_rate_hz > 0) {
        lag_.add(now_ - seconds_at(snapshot.server_tick), now_);
        meet(snapshot);
        for (const auto& sighting : snapshot.sightings) {
            hear(sighting);
        }
        std::ranges::for_each(snapshot.held, [this](const HeldPose& pose) { hear(pose); });
    }
}

void AvatarMotion::carry(const SceneMove& move) {
    scene_ = move.now();
    for (auto& [player, person] : people_) {
        person.motion.carry(move);
        person.walk.carry(move);
        if (person.last_pose) {
            person.last_pose->offset = move(person.last_pose->offset);
        }
    }
    for (auto& pose : poses_) {
        pose.offset = move(pose.offset);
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
        person.yaw += body::shortest_turn(person.yaw, person.motion.yaw()) *
                      (person.last_pose ? body::share_of_way(seconds, kTurnSeconds) : 1.0F);
        const auto place = person.motion.place();
        auto& pose = poses_.emplace_back(AvatarPose{.player = player,
                                                    .offset = {place.x, place.y, place.z},
                                                    .yaw = person.yaw,
                                                    .scale = person.motion.scale(),
                                                    .name = person.name,
                                                    .look = person.look,
                                                    .is_blocked = person.is_blocked,
                                                    .companion = person.companion});
        person.held.advance(seconds, server_now());
        hold(pose, person, seconds);
        pose.offset = wire_of(person.walk.next(vector_of(pose.offset), person.motion.path_speed(), seconds));
        steps_back_ += person.walk.take_steps_back();
        if (person.last_pose && seconds > 0.0F && pose.scale > 0.0F) {
            walk(pose, *person.last_pose, seconds);
        }
        person.last_pose = pose;
    }
}

void AvatarMotion::start_again(const AvatarSnapshot& snapshot, const Scene& scene) {
    visit_ = snapshot.visit;
    first_tick_ = snapshot.server_tick;
    tick_rate_hz_ = snapshot.tick_rate_hz;
    scene_ = scene;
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
        const auto companion = snapshot.companions.find(player);
        person.companion = companion != snapshot.companions.end() ? companion->second : CompanionRole::None;
        person.look = i < snapshot.looks.size() ? snapshot.looks[i] : nullptr;
        if (person.is_blocked) {
            person.held = {};
        }
    }
}

void AvatarMotion::hear(const Sighting& sighting) {
    const auto& avatar = sighting.avatar;
    const auto person = people_.find(PlayerId{avatar.player_id()});
    if (person == people_.end()) {
        return;
    }
    const auto& place = avatar.position();
    person->second.motion.hear({.at = seconds_at(sighting.tick),
                                .place = vector_of(scene_.from(place)),
                                .velocity = vector_of(scene_.speed_from(place, avatar.velocity())),
                                .yaw = scene_.yaw_from(place, avatar.yaw()),
                                .scale = avatar.scale(),
                                .sequence = avatar.sequence()},
                               server_now());
}

void AvatarMotion::hear(const HeldPose& pose) {
    const auto person = people_.find(pose.player);
    if (person != people_.end() && !person->second.is_blocked) {
        person->second.held.hear(seconds_at(pose.tick), pose.body, server_now());
    }
}

void AvatarMotion::hold(AvatarPose& pose, Person& person, float seconds) {
    if (person.held.body()) {
        person.body = *person.held.body();
        pose.tracked = person.body;
    }
    const auto way = pose.tracked ? seconds : -seconds;
    person.body_share = std::clamp(person.body_share + way / kHoldSeconds, 0.0F, 1.0F);
    const auto share = body::smooth(0.0F, 1.0F, person.body_share);
    pose.yaw += body::shortest_turn(pose.yaw, person.body.yaw) * share;
    const auto to_head =
        BodyPlace{.yaw = pose.yaw, .scale = pose.scale}.to_world({person.body.eyes.x, 0.0F, person.body.eyes.z});
    pose.offset = {pose.offset.x() - to_head.x * share, pose.offset.y(), pose.offset.z() - to_head.z * share};
}

void AvatarMotion::walk(AvatarPose& pose, const AvatarPose& last, float seconds) {
    const auto metres =
        std::hypot(pose.offset.x() - last.offset.x(), pose.offset.z() - last.offset.z()) / pose.scale;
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
