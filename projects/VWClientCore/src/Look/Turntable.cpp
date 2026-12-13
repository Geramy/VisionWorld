#include <VWClientCore/Look/Turntable.hpp>

#include <cmath>

namespace vw::client {
namespace {

/// To the other side and back.
constexpr float kSeconds = 14.0F;

}  // namespace

void Turntable::turn(float angle) {
    if (angle != 0.0F) {
        angle_ = body::shortest_turn(0.0F, angle_ + angle);
        is_held_ = true;
    }
}

void Turntable::advance(float seconds) {
    if (!is_held_) {
        seconds_ = std::fmod(seconds_ + seconds, kSeconds);
        angle_ = swing_ * std::cos(body::kFullTurn * seconds_ / kSeconds);
    }
}

}  // namespace vw::client
