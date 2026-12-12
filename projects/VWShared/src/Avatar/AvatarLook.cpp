#include <VWShared/Avatar/AvatarLook.hpp>

#include <algorithm>
#include <cmath>

namespace vw::avatar {
namespace {

constexpr float kSteps = 127.0F;

bool is_plain(char letter) {
    return (letter >= 'a' && letter <= 'z') || (letter >= '0' && letter <= '9') || letter == '_';
}

}  // namespace

bool AvatarLook::set_person(std::string_view name) {
    if (name.size() > kMaxPersonName || !std::ranges::all_of(name, is_plain)) {
        return false;
    }
    person_ = name;
    return true;
}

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

bool AvatarLook::has_sliders() const {
    return std::ranges::any_of(sliders_, [](auto amount) { return amount != 0; });
}

}  // namespace vw::avatar
