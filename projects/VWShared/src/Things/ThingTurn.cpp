#include <VWShared/Things/ThingTurn.hpp>

#include <cmath>

namespace vw::things {
namespace {

float length_of(float x, float y, float z, float w) {
    return std::sqrt(x * x + y * y + z * z + w * w);
}

}  // namespace

ThingTurn ThingTurn::of(const avatar::Rotation& rotation) {
    const auto length = length_of(rotation.x, rotation.y, rotation.z, rotation.w);
    if (!std::isfinite(length) || length < 1.0e-6F) {
        return {};
    }
    const auto factor = (rotation.w < 0.0F ? -kOne : kOne) / length;
    const auto whole = [&](float value) {
        return static_cast<std::int16_t>(std::lround(value * factor));
    };
    return {.x = whole(rotation.x),
            .y = whole(rotation.y),
            .z = whole(rotation.z),
            .w = whole(rotation.w)};
}

ThingTurn ThingTurn::about_up(float radians) {
    return of({.y = std::sin(radians / 2.0F), .w = std::cos(radians / 2.0F)});
}

avatar::Rotation ThingTurn::rotation() const {
    const avatar::Rotation raw{.x = static_cast<float>(x),
                               .y = static_cast<float>(y),
                               .z = static_cast<float>(z),
                               .w = static_cast<float>(w)};
    const auto length = length_of(raw.x, raw.y, raw.z, raw.w);
    if (length < 1.0F) {
        return {};
    }
    return {raw.x / length, raw.y / length, raw.z / length, raw.w / length};
}

bool ThingTurn::is_valid() const {
    constexpr float kRounding = 4.0F;
    const auto length = length_of(static_cast<float>(x), static_cast<float>(y),
                                  static_cast<float>(z), static_cast<float>(w));
    return w >= 0 && std::abs(length - kOne) <= kRounding;
}

}  // namespace vw::things
