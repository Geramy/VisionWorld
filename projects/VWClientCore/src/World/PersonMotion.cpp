#include <VWClientCore/World/PersonMotion.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

using body::length;

/// Speed is measured over this much of the path.
constexpr double kMomentSeconds = 0.01;
/// A smaller difference is not worth making up for.
constexpr float kSeenMetres = 0.0005F;
constexpr float kSeenMetresPerSecond = 0.005F;
/// The server says little about those who stand still. That tells nothing about how often
/// news comes once they walk, and they would be shown later than needed for a while.
constexpr double kQuietSeconds = 0.3;
constexpr float kStillMetres = 0.01F;

}  // namespace

void PersonMotion::hear(const PersonPath::Spot& spot, double server_now) {
    if (path_.is_empty()) {
        path_.add(spot);
        play_out_.start(server_now);
        return;
    }
    // Most of it was heard before, and the rest takes some work.
    if (!path_.is_news(spot)) {
        return;
    }
    const auto newest = path_.newest();
    const auto stood = spot.at - newest > kQuietSeconds && path_.is_at_end(spot.place, kStillMetres);
    const auto place_before = path_.place_at(play_out_.shown_at());
    const auto speed_before = path_speed();
    if (path_.add(spot) == PersonPath::News::Jumped) {
        error_ = {};
        return;
    }
    if (path_.newest() > newest && !stood) {
        play_out_.learn(path_.newest(), path_.newest_gap(), server_now);
    }
    const auto off = place_before - path_.place_at(play_out_.shown_at());
    const auto speed_off = speed_before - path_speed();
    if (length(off) > kSeenMetres || length(speed_off) > kSeenMetresPerSecond) {
        error_.begin(error_.metres() + off, error_.metres_per_second() + speed_off);
    }
}

void PersonMotion::advance(float seconds, double server_now) {
    error_.advance(seconds);
    play_out_.advance(seconds, server_now, PersonPath::kSmoothSeconds / 2.0);
    path_.forget_before(play_out_.shown_at());
}

avatar::Vector3 PersonMotion::path_speed() const {
    return (path_.place_at(play_out_.shown_at()) - path_.place_at(play_out_.shown_at() - kMomentSeconds)) *
           static_cast<float>(1.0 / kMomentSeconds);
}

}  // namespace vw::client
