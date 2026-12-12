#include <VWClientCore/View/Journey.hpp>

#include <algorithm>

namespace vw::client {

bool Journey::advance(std::uint32_t visit, bool is_asking, bool has_land, float seconds) {
    constexpr float kDarkenSeconds = 0.25F;
    constexpr float kLightUpSeconds = 0.8F;
    constexpr float kPatienceSeconds = 10.0F;

    if (shown_visit_ == 0) {
        // There was nothing before, so nothing has to disappear.
        shown_visit_ = visit;
        return visit != 0;
    }
    waited_ += seconds;
    awaits_land_ = awaits_land_ && !has_land && waited_ < kPatienceSeconds;
    const bool is_elsewhere = visit != shown_visit_;
    is_under_way_ = is_asking || is_elsewhere || awaits_land_;
    darkness_ = std::clamp(
        darkness_ + (is_under_way_ ? seconds / kDarkenSeconds : -seconds / kLightUpSeconds), 0.0F,
        1.0F);
    if (!is_elsewhere || darkness_ < 1.0F) {
        return false;
    }
    shown_visit_ = visit;
    awaits_land_ = true;
    waited_ = 0.0F;
    return true;
}

}  // namespace vw::client
