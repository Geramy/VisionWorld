#include <VWClientCore/View/EyeLevel.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace vw::client {

void EyeLevel::follow(float eyes, bool is_walking, float seconds) {
    if (is_asked_.exchange(false)) {
        is_measuring_ = true;
        still_.reset();
    }
    if (!players_eyes_) {
        // Right from the first frame. The measurement corrects it.
        players_eyes_ = eyes;
        lift_ = avatars_eyes() - eyes;
    }
    if (is_walking) {
        still_.reset();
        return;
    }
    if (is_measuring_) {
        measure(eyes, seconds);
    }
    constexpr float kSmoothSeconds = 0.4F;
    lift_ = std::lerp(lift_, avatars_eyes() - *players_eyes_,
                      1.0F - std::exp(-seconds / kSmoothSeconds));
}

void EyeLevel::measure(float eyes, float seconds) {
    constexpr float kStillSeconds = 1.0F;
    constexpr float kStillMetres = 0.02F;
    if (!still_) {
        still_ = Stillness{eyes, eyes};
    }
    still_->lowest = std::min(still_->lowest, eyes);
    still_->highest = std::max(still_->highest, eyes);
    if (still_->highest - still_->lowest > kStillMetres) {
        still_.reset();
        return;
    }
    still_->seconds += seconds;
    still_->sum += eyes * seconds;
    if (still_->seconds >= kStillSeconds) {
        players_eyes_ = still_->sum / still_->seconds;
        news_ = players_eyes_;
        is_measuring_ = false;
        still_.reset();
    }
}

std::optional<float> EyeLevel::take_measured() {
    return std::exchange(news_, std::nullopt);
}

}  // namespace vw::client
