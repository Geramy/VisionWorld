#include <VWClientCore/Loose/ThingMotion.hpp>

#include <VWPhysics/Core/Moving.hpp>

namespace vw::client {
namespace {

/// Further than this it was put elsewhere, and did not go there.
constexpr double kJumpMetres = 5.0;
/// A smaller difference is not worth making up for.
constexpr float kSeenMetres = 0.0005F;
constexpr float kSeenMetresPerSecond = 0.005F;

[[nodiscard]] avatar::Vector3 vector(const physics::Real3& v) { return {v.x, v.y, v.z}; }

}  // namespace

void ThingMotion::hear(const ThingPath::Moment& moment, double server_now) {
    if (path_.is_empty()) {
        path_.add(moment);
        play_out_.start(server_now);
        return;
    }
    const auto newest = path_.newest().at;
    const auto before = shown();
    if (!path_.add(moment)) {
        return;
    }
    if (path_.newest().at > newest) {
        play_out_.learn(path_.newest().at, path_.newest_gap(), server_now);
    }
    keep_shown(before);
}

void ThingMotion::advance(float seconds, double server_now) {
    error_.advance(seconds);
    play_out_.advance(seconds, server_now);
    path_.forget_before(play_out_.shown_at());
}

void ThingMotion::take_over(const ThingPath::Moment& shown) {
    error_ = {};
    keep_shown(shown);
}

ThingPath::Moment ThingMotion::shown() const {
    auto moment = path_.moment_at(play_out_.shown_at());
    const auto metres = error_.metres();
    const auto speed = error_.metres_per_second();
    moment.place = physics::moved_on(moment.place, {metres.x, metres.y, metres.z});
    moment.speed += physics::Real3{speed.x, speed.y, speed.z};
    return moment;
}

void ThingMotion::keep_shown(const ThingPath::Moment& before) {
    const auto now = path_.moment_at(play_out_.shown_at());
    const auto way = before.place - now.place;
    if (way.length() > kJumpMetres) {
        error_ = {};
        return;
    }
    const auto off = physics::Real3::from(way);
    const auto speed_off = before.speed - now.speed;
    if (off.length() > kSeenMetres || speed_off.length() > kSeenMetresPerSecond) {
        error_.begin(vector(off), vector(speed_off));
    }
}

}  // namespace vw::client
