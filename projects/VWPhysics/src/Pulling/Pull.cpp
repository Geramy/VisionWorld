#include <VWPhysics/Pulling/Pull.hpp>

#include <cmath>
#include <numbers>

namespace vw::physics {
namespace {

[[nodiscard]] bool is_number(const Real3& v) { return std::isfinite(v.dot(v)); }

/// The way from one turn to another as an axis times about the radians.
[[nodiscard]] Real3 way_between(const Turn& from, const Turn& to) {
    const auto change = to * from.back();
    const auto twice = change.w < 0.0F ? -2.0F : 2.0F;
    return Real3{change.x, change.y, change.z} * twice;
}

/// What has to be done in one kilogram metre, or about each axis, for a change of the spin.
[[nodiscard]] float effort_of(const Body& body, const Turn& turn, const Real3& change) {
    const auto own = turn.back().apply(change);
    return Real3{own.x / body.ease.x, own.y / body.ease.y, own.z / body.ease.z}.length();
}

[[nodiscard]] float share_of(float wanted, float most) {
    return wanted > most ? most / wanted : 1.0F;
}

}  // namespace

bool Pull::is_valid() const {
    constexpr float kSlack = 0.01F;
    const auto squared = turn.x * turn.x + turn.y * turn.y + turn.z * turn.z + turn.w * turn.w;
    return place.is_valid() && std::fabs(squared - 1.0F) < kSlack && is_number(speed) &&
           is_number(spin) && most_newtons >= 0.0F && most_newton_metres >= 0.0F &&
           hertz > 0.0F && std::isfinite(most_newtons + most_newton_metres + hertz);
}

Gain Pull::gain(const Body& body, const Stand& stand, const Flight& flight, const Gain& others,
                float seconds) const {
    // A spring with just so much damping that it does not swing, taken at the end of the step.
    // So it stays calm however strong it is.
    const auto quick = 2.0F * std::numbers::pi_v<float> * hertz * seconds;
    const auto fade = 1.0F / (1.0F + 2.0F * quick + quick * quick);
    const auto towards = quick * quick / seconds * fade;

    const auto way = Real3::from(place - stand.place) - speed * seconds;
    const auto wanted = speed + (flight.speed - speed) * fade + way * towards;
    const auto change = wanted - flight.speed - others.speed * seconds;
    const auto share = share_of(change.length() * body.kilograms, most_newtons * seconds);

    const auto turning = way_between(stand.turn, turn) - spin * seconds;
    const auto wanted_spin = spin + (flight.spin - spin) * fade + turning * towards;
    const auto twist = wanted_spin - flight.spin - others.spin * seconds;
    const auto twist_share =
        share_of(effort_of(body, stand.turn, twist), most_newton_metres * seconds);

    return {change * (share / seconds), twist * (twist_share / seconds)};
}

}  // namespace vw::physics
