#include <VWClientCore/Movement/HeldPinchDiary.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>

namespace vw::client {
namespace {

/// The length of what separates them stays exact for small angles, unlike their product.
float degrees_between(const wire::Vec3& a, const wire::Vec3& b) {
    const auto apart = std::hypot(a.x() - b.x(), a.y() - b.y(), a.z() - b.z());
    return 2.0F * std::asin(std::min(apart / 2.0F, 1.0F)) * 180.0F / std::numbers::pi_v<float>;
}

wire::Vec3 direction_of(const HeadPose& head) {
    return {-std::sin(head.yaw) * std::cos(head.pitch), std::sin(head.pitch),
            -std::cos(head.yaw) * std::cos(head.pitch)};
}

const char* words_for(Hand hand) {
    switch (hand) {
        case Hand::Left:
            return "the left hand";
        case Hand::Right:
            return "the right hand";
        case Hand::Unknown:
            return "an unknown hand";
    }
    return "";
}

const char* words_for(PinchUse use) {
    switch (use) {
        case PinchUse::Moves:
            return "that walks";
        case PinchUse::Clicks:
            return "that clicks";
        case PinchUse::Either:
            return "that does both";
    }
    return "";
}

}  // namespace

std::optional<std::string> HeldPinchDiary::update(const std::optional<Pinch>& pinch,
                                                  const HeadPose& head, float seconds) {
    std::optional<std::string> line;
    if (entry_ && (!pinch || pinch->number != entry_->pinch.number)) {
        line = finish();
    }
    if (pinch && !entry_) {
        entry_ = Entry{.pinch = *pinch, .head = head};
        seconds = 0.0F;
    }
    if (pinch) {
        write(*pinch, head, seconds);
    }
    return line;
}

void HeldPinchDiary::write(const Pinch& pinch, const HeadPose& head, float seconds) {
    auto& entry = *entry_;
    entry.seconds += seconds;
    // It can become known late.
    entry.pinch.hand = pinch.hand;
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
    entry.head_degrees =
        std::max(entry.head_degrees, degrees_between(direction_of(entry.head), direction_of(head)));
}

std::optional<std::string> HeldPinchDiary::finish() {
    const auto entry = *entry_;
    entry_.reset();
    if (entry.seconds < kShortestSeconds) {
        return std::nullopt;
    }
    char text[240];
    std::snprintf(text, sizeof(text),
                  "Held a pinch of %s %s for %.1f s: the ray was there in %d of %d frames and turned %.1f degrees, "
                  "the hand moved %.1f cm, the head turned %.1f degrees",
                  words_for(entry.pinch.hand), words_for(entry.pinch.use), static_cast<double>(entry.seconds), entry.frames_with_ray, entry.frames,
                  static_cast<double>(entry.ray_degrees), static_cast<double>(entry.hand_metres) * 100.0,
                  static_cast<double>(entry.head_degrees));
    return text;
}

}  // namespace vw::client
