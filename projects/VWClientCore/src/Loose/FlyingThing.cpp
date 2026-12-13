#include <VWClientCore/Loose/FlyingThing.hpp>

#include <VWPhysics/Core/Moving.hpp>
#include <VWPhysics/World/Settings.hpp>

namespace vw::client {
namespace {

constexpr double kStep = 1.0 / physics::Settings::kStepsPerSecond;
/// What packing a place and a speed loses, and a little more. See LooseMoveWire.
constexpr float kSameMetres = 0.01F;
constexpr float kSameMetresPerSecond = 0.05F;

}  // namespace

void FlyingThing::went_on(const physics::BodyView& view) {
    went_.push_back({.at = kStep * static_cast<double>(went_.size()),
                     .place = view.place,
                     .turn = view.turn,
                     .speed = view.speed,
                     .spin = view.spin,
                     .is_at_rest = view.is_asleep});
    if (went_.size() == 1) {
        keep_shown();
    }
}

std::optional<FlyingThing::Correction> FlyingThing::compare(const ThingPath::Moment& word,
                                                            int steps_after) {
    if (steps_after < 0 || static_cast<std::size_t>(steps_after) >= went_.size()) {
        return std::nullopt;
    }
    const auto first = static_cast<std::size_t>(steps_after);
    const Correction correction{.metres = physics::Real3::from(word.place - went_[first].place),
                                .metres_per_second = word.speed - went_[first].speed};
    if (correction.metres.length() < kSameMetres &&
        correction.metres_per_second.length() < kSameMetresPerSecond) {
        return std::nullopt;
    }
    for (auto i = first; i < went_.size(); ++i) {
        went_[i].place = physics::moved_on(went_[i].place, correction.metres);
        went_[i].speed += correction.metres_per_second;
    }
    keep_shown();
    return correction;
}

void FlyingThing::advance(float seconds, float share) {
    error_.advance(seconds);
    share_ = share;
    shown_ = path_at(share);
    const auto metres = error_.metres();
    const auto speed = error_.metres_per_second();
    shown_.place = physics::moved_on(shown_.place, {metres.x, metres.y, metres.z});
    shown_.speed += physics::Real3{speed.x, speed.y, speed.z};
}

ThingPath::Moment FlyingThing::path_at(float share) const {
    if (went_.size() < 2) {
        return went_.empty() ? shown_ : went_.back();
    }
    ThingPath path;
    path.add(went_[went_.size() - 2]);
    path.add(went_.back());
    return path.moment_at(went_.back().at - kStep * (1.0 - static_cast<double>(share)));
}

void FlyingThing::keep_shown() {
    const auto now = path_at(share_);
    const auto off = physics::Real3::from(shown_.place - now.place);
    const auto speed_off = shown_.speed - now.speed;
    error_.begin({off.x, off.y, off.z}, {speed_off.x, speed_off.y, speed_off.z});
}

}  // namespace vw::client
