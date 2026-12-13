#include <VWClientCore/Movement/HeldPinchDiary.hpp>

#include <VWClientCore/Movement/HeldWalk.hpp>

#include <algorithm>
#include <cmath>
#include <format>
#include <limits>
#include <numbers>

namespace vw::client {
namespace {

constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;

/// The length of what separates them stays exact for small angles, unlike their product.
float degrees_between(const wire::Vec3& a, const wire::Vec3& b) {
    const auto apart = std::hypot(a.x() - b.x(), a.y() - b.y(), a.z() - b.z());
    return 2.0F * std::asin(std::min(apart / 2.0F, 1.0F)) / kDegree;
}

wire::Vec3 direction_of(const HeadPose& head) {
    return {-std::sin(head.yaw) * std::cos(head.pitch), std::sin(head.pitch),
            -std::cos(head.yaw) * std::cos(head.pitch)};
}

wire::Vec3 way_between(const wire::Vec3& from, const wire::Vec3& to) {
    const auto x = to.x() - from.x();
    const auto y = to.y() - from.y();
    const auto z = to.z() - from.z();
    const auto length = std::max(std::hypot(x, y, z), 1e-6F);
    return {x / length, y / length, z / length};
}

std::string_view words_for(Hand hand) {
    return hand == Hand::Left ? "left hand" : hand == Hand::Right ? "right hand" : "unknown hand";
}

std::string_view words_for(PinchUse use) {
    return use == PinchUse::Moves ? "walks" : use == PinchUse::Clicks ? "clicks" : "does both";
}

}  // namespace

std::optional<std::string> HeldPinchDiary::update(const std::optional<Pinch>& pinch,
                                                  const Scene& scene, float seconds) {
    std::optional<std::string> line;
    if (entry_ && (!pinch || pinch->number != entry_->pinch.number)) {
        line = finish();
    }
    if (pinch && !entry_) {
        entry_ = Entry{.pinch = *pinch, .head = scene.head, .look = look_of(*pinch, scene)};
        seconds = 0.0F;
    }
    if (pinch) {
        write(*pinch, scene, seconds);
    }
    return line;
}

void HeldPinchDiary::write(const Pinch& pinch, const Scene& scene, float seconds) {
    auto& entry = *entry_;
    entry.seconds += seconds;
    // It can become known late.
    entry.pinch.hand = pinch.hand;
    entry.taker = scene.taker;
    ++entry.frames;
    if (pinch.ray_now) {
        ++entry.frames_with_ray;
        if (pinch.ray) {
            entry.ray_degrees = std::max(
                entry.ray_degrees, degrees_between(pinch.ray->direction, pinch.ray_now->direction));
        }
    }
    entry.hand_metres =
        std::max(entry.hand_metres, std::hypot(pinch.x - entry.pinch.x, pinch.y - entry.pinch.y,
                                               pinch.z - entry.pinch.z));
    entry.head_degrees = std::max(
        entry.head_degrees, degrees_between(direction_of(entry.head), direction_of(scene.head)));
    entry.walked_metres += scene.walk.metres;
    constexpr float kMoves = 0.1F;
    entry.is_moving = seconds > 0.0F && scene.walk.metres > kMoves * seconds;
    entry.is_still_asked = scene.walk.is_asked;
    if (entry.is_moving && entry.moving_after < 0.0F) {
        entry.moving_after = entry.seconds;
    }
    entry.times_put_back += scene.walk.was_put_back ? 1 : 0;
    entry.is_asked |= scene.walk.is_asked;
    entry.is_travelling |= scene.walk.is_travelling;
}

std::string HeldPinchDiary::look_of(const Pinch& pinch, const Scene& scene) {
    if (!pinch.ray) {
        return "came without a look";
    }
    const auto& way = pinch.ray->direction;
    const auto aside = std::remainder(std::atan2(-way.x(), -way.z()) - scene.head.yaw,
                                      2 * std::numbers::pi_v<float>) / kDegree;
    const auto up = std::asin(std::clamp(way.y(), -1.0F, 1.0F)) / kDegree;
    auto text = std::format("looked {:.0f} degrees {} of the head's middle and {:.0f} {} the horizon, the head {:.0f} {}",
                            std::abs(aside), aside < 0.0F ? "right" : "left", std::abs(up),
                            up < 0.0F ? "below" : "above", std::abs(scene.head.pitch / kDegree),
                            scene.head.pitch < 0.0F ? "below" : "above");
    if (std::abs(pinch.ray_began_ahead) > 1.0F) {
        text += std::format(" (the system's ray began {:.0f} m ahead)", pinch.ray_began_ahead);
    }
    auto nearest = std::numeric_limits<float>::max();
    std::string_view name;
    bool is_lit = false;
    for (std::size_t i = 0; i < std::min(scene.buttons.size(), scene.names.size()) && !is_lit; ++i) {
        if (const auto& place = scene.buttons[i]) {
            const auto degrees = degrees_between(way, way_between(pinch.ray->origin, place->centre));
            is_lit = pinch.area != 0 && place->area == pinch.area;
            if (degrees < nearest || is_lit) {
                nearest = degrees;
                name = scene.names[i];
            }
        }
    }
    return text + (name.empty() ? std::string{", no button was there"}
                                : std::format(", {:.1f} degrees beside the {}button {}", nearest,
                                              is_lit ? "lit " : "", name));
}

std::string HeldPinchDiary::outcome_of(const Entry& entry) {
    constexpr float kStep = 0.05F;
    std::string text;
    if (!entry.taker.empty()) {
        text = std::format("{} took it", entry.taker);
    } else if (entry.walked_metres >= kStep) {
        text = std::format("it walked {:.2f} m, moving after {:.2f} s, until {}", entry.walked_metres,
                           entry.moving_after,
                           entry.is_moving        ? "the fingers opened"
                           : entry.is_still_asked ? "something blocked the way"
                                                  : "they stood beside somebody or used other controls");
    } else if (entry.pinch.use == PinchUse::Clicks) {
        text = "nobody took it";
    } else {
        const auto start = entry.pinch.use == PinchUse::Either ? HeldWalk::kEitherStartSeconds
                                                               : HeldWalk::kStartSeconds;
        text = std::format("it did not walk: {}",
                           entry.is_travelling     ? "the player is on the way to another place"
                           : entry.is_asked          ? "something blocks the way"
                           : entry.seconds <= start  ? "too short"
                                                     : "nothing there to walk to");
    }
    if (entry.times_put_back > 0) {
        text += std::format(", and the server put the player back {} times", entry.times_put_back);
    }
    return text;
}

std::optional<std::string> HeldPinchDiary::finish() {
    const auto entry = *entry_;
    entry_.reset();
    return std::format(
        "Pinch {} of the {}, which {}, {:.2f} s: {}; {}. The ray was there in {} of {} frames and turned "
        "{:.1f} degrees, the hand moved {:.1f} cm, the head turned {:.1f} degrees",
        entry.pinch.number, words_for(entry.pinch.hand), words_for(entry.pinch.use), entry.seconds,
        entry.look, outcome_of(entry), entry.frames_with_ray, entry.frames, entry.ray_degrees,
        entry.hand_metres * 100.0F, entry.head_degrees);
}

}  // namespace vw::client
