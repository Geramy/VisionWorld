#include <VWPairing/Place/CommonPlace.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace vw::pairing {
namespace {

/// Sights further apart than this were a mistake, or one of the devices lost its way.
constexpr float kMostMetres = 0.05F;
constexpr float kMostRadians = 0.05F;

avatar::Rotation around_up(float radians) {
    return {0.0F, std::sin(radians / 2), 0.0F, std::cos(radians / 2)};
}

/// The part of a turn that goes around the upright axis.
float turn_around_up(const avatar::Rotation& turn) {
    return 2.0F * std::atan2(turn.y, turn.w);
}

/// How much of it does not.
float tilt_of(const avatar::Rotation& turn) {
    return 2.0F * std::asin(std::min(std::hypot(turn.x, turn.z), 1.0F));
}

float middle_of(std::vector<float> values) {
    const auto middle = values.begin() + static_cast<std::ptrdiff_t>(values.size() / 2);
    std::ranges::nth_element(values, middle);
    return *middle;
}

}  // namespace

std::optional<CommonPlace> CommonPlace::find(std::span<const SharedSight> sights) {
    std::vector<float> turns;
    for (const auto& sight : sights) {
        const auto turn = sight.seen_by_glasses.turn * sight.known_by_phone.turn.inverse();
        if (tilt_of(turn) < kMostRadians) {
            turns.push_back(turn_around_up(turn));
        }
    }
    if (turns.size() < kFewestSights) {
        return std::nullopt;
    }
    // Measured from the first, so that no turn jumps from half a circle to minus half.
    constexpr float kCircle = 6.283185307F;
    const auto first = turns.front();
    std::ranges::transform(turns, turns.begin(), [&](float turn) { return std::remainder(turn - first, kCircle); });
    const auto turn = middle_of(turns);

    CommonPlace place;
    place.phone_room_.turn = around_up(first + turn);
    std::vector<float> x;
    std::vector<float> y;
    std::vector<float> z;
    for (const auto& sight : sights) {
        const auto begin = sight.seen_by_glasses.position -
                           place.phone_room_.turn.turn(sight.known_by_phone.position);
        x.push_back(begin.x);
        y.push_back(begin.y);
        z.push_back(begin.z);
    }
    auto& begin = place.phone_room_.position;
    begin = {middle_of(x), middle_of(y), middle_of(z)};

    std::vector<float> apart;
    for (std::size_t i = 0; i < x.size(); ++i) {
        apart.push_back(std::hypot(x[i] - begin.x, y[i] - begin.y, z[i] - begin.z));
    }
    std::ranges::transform(turns, turns.begin(), [&](float one) { return std::abs(one - turn); });
    place.spread_metres_ = middle_of(apart);
    place.spread_radians_ = middle_of(turns);
    if (place.spread_metres_ > kMostMetres || place.spread_radians_ > kMostRadians) {
        return std::nullopt;
    }
    return place;
}

}  // namespace vw::pairing
