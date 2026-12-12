#include <VWShared/Avatar/AvatarLook.hpp>

#include <algorithm>
#include <cmath>

namespace vw::avatar {
namespace {

constexpr float kSteps = 127.0F;

}  // namespace

float AvatarLook::slider(LookSlider slider) const {
    return static_cast<float>(sliders_[static_cast<std::size_t>(slider)]) / kSteps;
}

void AvatarLook::set_slider(LookSlider slider, float amount) {
    const auto within = std::isnan(amount)
                            ? 0.0F
                            : std::clamp(amount, Skeleton::kSliders[slider].lowest, 1.0F);
    sliders_[static_cast<std::size_t>(slider)] =
        static_cast<std::int8_t>(std::lround(within * kSteps));
}

}  // namespace vw::avatar
