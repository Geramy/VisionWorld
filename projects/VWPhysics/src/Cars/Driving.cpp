#include <VWPhysics/Cars/Driving.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace vw::physics {
namespace {

constexpr float kGravity = 9.81F;
/// How much of its sliding a tyre takes away in one step. Less than all, as a push at one
/// wheel also turns the car and so moves the others.
constexpr float kAtOnce = 0.7F;
/// How much nearer to the middle of the mass tyres push than where they are. So cars lean in
/// curves, and only very rarely turn over.
constexpr float kSteady = 0.7F;
/// Slower than this, a car that nobody drives is parked.
constexpr float kParkedMetresPerSecond = 0.5F;
/// What tyres and the engine take away by themselves, as a share of the weight.
constexpr float kRolling = 0.015F;
constexpr float kEngineHolds = 0.04F;

}  // namespace

CarMake CarMake::small_car() {
    CarMake make;
    for (const auto side : {-0.72F, 0.72F}) {
        make.wheels[make.wheel_count++] = {.at = {side, -0.15F, -1.3F}, .steers = true,
                                           .drives = true};
        make.wheels[make.wheel_count++] = {.at = {side, -0.15F, 1.3F}};
    }
    return make;
}

Driving::Driving(const BodyView& body, const CarMake& make, const CarWishes& wishes,
                 const Real3& up, float step_seconds)
    : body_(body),
      make_(make),
      wishes_{.ahead = std::clamp(wishes.ahead, -1.0F, 1.0F),
              .aside = std::clamp(wishes.aside, -1.0F, 1.0F),
              .brake = std::clamp(wishes.brake, 0.0F, 1.0F)},
      up_(up),
      ahead_(body.turn.apply({0.0F, 0.0F, -1.0F})),
      right_(body.turn.apply({1.0F, 0.0F, 0.0F})),
      seconds_(step_seconds) {
    // Nobody turns the wheels further than the tyres can hold, so fast cars do not spin.
    const auto along = body.speed.dot(ahead_);
    const auto holds = 0.8F * make.grip * kGravity * make.wheelbase /
                       std::max(along * along, 1.0F);
    turned_ = wishes_.aside * std::min(make.sharpest_turn, holds);
    const auto driving = std::count_if(make.wheels.begin(), make.wheels.begin() + make.wheel_count,
                                       [](const Wheel& wheel) { return wheel.drives; });
    driving_wheels_ = static_cast<float>(std::max<std::ptrdiff_t>(driving, 1));
}

Driving::Contact Driving::contact_of(const Wheel& wheel, const Road& road, float share) const {
    Contact contact{.wheel = &wheel, .road = &road};
    contact.at = body_.turn.apply({wheel.at.x, wheel.at.y - road.metres, wheel.at.z});
    const auto speed = body_.speed + body_.spin.cross(contact.at) - road.speed;
    const auto off = speed.dot(road.normal);
    contact.speed = speed - road.normal * off;

    // Where the spring is at the end of the step, so that it never swings by itself.
    const auto pressed = make_.travel + wheel.radius - road.metres;
    const auto stiff = share * kGravity / (make_.pressed_at_rest * make_.travel);
    const auto held = 2.0F * make_.damping * std::sqrt(stiff * share);
    const auto closing = kGravity * seconds_ * road.normal.dot(up_) - off;
    // Nothing gives way behind the end of the spring.
    constexpr float kEnd = 8.0F;
    const auto beyond = std::max(pressed - make_.travel, 0.0F) * kEnd;
    const auto now = held + stiff * seconds_;
    contact.load = std::max(
        (stiff * (pressed + beyond) + now * closing) / (1.0F + now * seconds_ / share), 0.0F);
    return contact;
}

float Driving::engine(const Wheel& wheel, float along) const {
    if (!wheel.drives || wishes_.ahead * along < -kParkedMetresPerSecond) {
        return 0.0F;
    }
    const auto most = std::min(make_.most_newtons,
                               make_.watts / std::max(std::fabs(along), 1.0F));
    return wishes_.ahead * most / driving_wheels_;
}

float Driving::brakes(float along, float to_stop) const {
    const auto weight = body_.kilograms * kGravity;
    const bool turns_back = wishes_.ahead * along < -kParkedMetresPerSecond;
    const bool is_parked =
        wishes_.ahead == 0.0F && std::fabs(along) < kParkedMetresPerSecond;
    auto held = weight * kRolling;
    if (turns_back || is_parked) {
        held += make_.braking_newtons;
    } else {
        held += make_.braking_newtons * wishes_.brake +
                (wishes_.ahead == 0.0F ? weight * kEngineHolds : 0.0F);
    }
    held /= static_cast<float>(make_.wheel_count);
    return std::clamp(to_stop, -held, held);
}

Real3 Driving::tyre(const Contact& contact, float share) const {
    const auto& normal = contact.road->normal;
    const auto wanted = contact.wheel->steers ? ahead_ + right_ * turned_ : ahead_;
    const auto flat = wanted - normal * wanted.dot(normal);
    constexpr float kShortest = 0.1F;
    if (flat.length() < kShortest) {
        return {};
    }
    const auto ahead = flat.normalized();
    const auto aside = ahead.cross(normal);

    // The weight pulls a car down a slope during the step as well.
    const auto slide = contact.speed * (kAtOnce * share / seconds_) - up_ * (share * kGravity);
    const auto along = contact.speed.dot(ahead);
    const auto force = ahead * (engine(*contact.wheel, along) + brakes(along, -slide.dot(ahead))) -
                       aside * slide.dot(aside);
    const auto most = make_.grip * contact.road->grip * contact.load;
    const auto size = force.length();
    return size > most ? force * (most / size) : force;
}

Push Driving::push(const Roads& roads) const {
    std::size_t touching = 0;
    for (std::size_t i = 0; i < make_.wheel_count; ++i) {
        touching += roads[i].has_value() ? 1 : 0;
    }
    Push all{.force = body_.speed * (-make_.air * body_.speed.length()), .torque = {}};
    // Each spring carries its part of the car, also while others are in the air.
    const auto share = body_.kilograms / static_cast<float>(std::max<std::size_t>(
                                             make_.wheel_count, 1));
    for (std::size_t i = 0; i < make_.wheel_count; ++i) {
        if (!roads[i] || roads[i]->metres >= make_.travel + make_.wheels[i].radius) {
            continue;
        }
        const auto contact = contact_of(make_.wheels[i], *roads[i], share);
        const auto& normal = roads[i]->normal;
        const auto up = normal * contact.load;
        const auto along = tyre(contact, body_.kilograms / static_cast<float>(touching));
        all.force += up + along;
        all.torque += contact.at.cross(up);
        const auto nearer = contact.at - normal * (kSteady * contact.at.dot(normal));
        all.torque += nearer.cross(along);
    }
    return all;
}

}  // namespace vw::physics
