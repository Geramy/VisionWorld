#include <VWClientCore/Jump/HeightTrack.hpp>

#include <cmath>

namespace vw::client {

void HeightTrack::add(double seconds, float height) {
    constexpr double kLongestGap = 0.1;
    constexpr float kFastestBody = 8.0F;
    if (count_ > 0) {
        const auto& last = sample(0);
        const auto passed = seconds - last.seconds;
        if (passed <= 0.0) {
            return;
        }
        if (passed > kLongestGap ||
            std::abs(height - last.height) > kFastestBody * static_cast<float>(passed)) {
            count_ = 0;
        }
    }
    samples_[count_ % kSamples] = {seconds, height};
    ++count_;
}

bool HeightTrack::is_ready() const {
    return count_ > 0 &&
           sample(0).seconds - sample(kept() - 1).seconds >= static_cast<double>(2.0F * kSpeedSeconds);
}

float HeightTrack::acceleration() const {
    return (speed_before(0.0F) - speed_before(kSpeedSeconds)) / kSpeedSeconds;
}

float HeightTrack::rise_in(float seconds) const {
    return height_before(0.0F) - height_before(seconds);
}

float HeightTrack::height_before(float seconds_ago) const {
    const auto wanted = sample(0).seconds - static_cast<double>(seconds_ago);
    for (std::size_t age = 1; age < kept(); ++age) {
        const auto& older = sample(age);
        if (older.seconds <= wanted) {
            const auto& newer = sample(age - 1);
            const auto share = (wanted - older.seconds) / (newer.seconds - older.seconds);
            return std::lerp(older.height, newer.height, static_cast<float>(share));
        }
    }
    return sample(kept() - 1).height;
}

float HeightTrack::speed_before(float seconds_ago) const {
    return (height_before(seconds_ago) - height_before(seconds_ago + kSpeedSeconds)) /
           kSpeedSeconds;
}

}  // namespace vw::client
