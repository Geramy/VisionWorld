#include <VWClientCore/Body/Blinking.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

namespace vw::client {

using namespace body;

namespace {

constexpr float kClosingSeconds = 0.07F;
constexpr float kOpeningSeconds = 0.15F;

}  // namespace

Blinking::Blinking(std::uint64_t person)
    : person_(person), seconds_left_(4.0F * trait(person, 100)) {}

void Blinking::advance(float seconds) {
    seconds_left_ -= seconds;
    if (seconds_left_ < -(kClosingSeconds + kOpeningSeconds)) {
        ++count_;
        const auto chance = trait(person_, 100 + count_);
        // Now and then twice in a row.
        seconds_left_ = chance < 0.12F ? 0.12F : 1.8F + 5.0F * chance;
    }
}

void Blinking::blink_soon() {
    if (seconds_left_ > 0.05F && seconds_left_ < 3.0F) {
        seconds_left_ = 0.05F;
    }
}

float Blinking::closed() const {
    if (seconds_left_ >= 0.0F) {
        return 0.0F;
    }
    const auto since = -seconds_left_;
    return since < kClosingSeconds
               ? since / kClosingSeconds
               : 1.0F - smooth(0.0F, 1.0F, (since - kClosingSeconds) / kOpeningSeconds);
}

void Blinking::write_to(avatar::BodyPose& pose) const {
    pose.set_face(avatar::FaceShape::EyeBlinkLeft, closed());
    pose.set_face(avatar::FaceShape::EyeBlinkRight, closed());
}

}  // namespace vw::client
