#pragma once

#include <VWShared/Avatar/Vector3.hpp>

#include <cstdint>

namespace vw::things {

/// The whole width, height and depth of a thing before it is turned, in millimetres.
struct ThingSize {
    static constexpr std::int32_t kSmallest = 10;
    static constexpr std::int32_t kLargest = 64'000;

    [[nodiscard]] static ThingSize cube(std::int32_t side) { return {side, side, side}; }

    [[nodiscard]] avatar::Vector3 metres() const {
        constexpr float kPerMetre = 1'000.0F;
        return {static_cast<float>(x) / kPerMetre, static_cast<float>(y) / kPerMetre,
                static_cast<float>(z) / kPerMetre};
    }

    [[nodiscard]] bool is_valid() const {
        const auto fits = [](std::int32_t side) { return side >= kSmallest && side <= kLargest; };
        return fits(x) && fits(y) && fits(z);
    }

    [[nodiscard]] bool operator==(const ThingSize&) const = default;

    std::int32_t x = 1'000;
    std::int32_t y = 1'000;
    std::int32_t z = 1'000;
};

}  // namespace vw::things
