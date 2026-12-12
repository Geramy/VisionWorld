#include <VWClientCore/Jump/SwingDetector.hpp>

namespace vw::client {
namespace {

constexpr float kFast = 2.0F;
constexpr float kSlow = 0.5F;
constexpr float kSwingSeconds = 0.35F;
constexpr float kSwingMetres = 0.25F;

bool swings_up(const HeightTrack& hand) {
    return hand.speed() > kFast && hand.rise_in(kSwingSeconds) > kSwingMetres;
}

}  // namespace

bool SwingDetector::watch(double seconds, const std::optional<float>& left,
                          const std::optional<float>& right, bool is_busy) {
    if (!left || !right) {
        return false;
    }
    left_.add(seconds, *left);
    right_.add(seconds, *right);
    if (is_busy) {
        is_ready_ = false;
        return false;
    }
    if (!left_.is_ready() || !right_.is_ready()) {
        return false;
    }
    if (!is_ready_) {
        is_ready_ = left_.speed() < kSlow && right_.speed() < kSlow;
        return false;
    }
    if (swings_up(left_) && swings_up(right_)) {
        is_ready_ = false;
        return true;
    }
    return false;
}

}  // namespace vw::client
