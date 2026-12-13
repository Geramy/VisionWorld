#include <VWShared/Land/CityPlacing.hpp>

#include <VWShared/Things/CityFrame.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace vw::land {
namespace {

using Spot = things::CityFrame::Spot;

constexpr auto kSide = static_cast<double>(CityPlace::kSizeMetres);

std::array<Spot, 4> corners_of(const CityPlace& city, const things::CityFrame& seen_from) {
    const things::CityFrame own{city};
    std::array<Spot, 4> corners{};
    for (std::size_t i = 0; i < corners.size(); ++i) {
        const auto x = static_cast<float>(i % 2 * CityPlace::kSizeMetres);
        const auto z = static_cast<float>(i / 2 * CityPlace::kSizeMetres);
        corners[i] = seen_from.spot_under(own.on_ground(x, z));
    }
    return corners;
}

/// Whether one side of `city` lies between it and all of the other.
bool parts(const CityPlace& city, const CityPlace& other, double tolerance) {
    const auto corners = corners_of(other, things::CityFrame{city});
    const auto all = [&](const auto& is_beyond) { return std::ranges::all_of(corners, is_beyond); };
    return all([&](const Spot& spot) { return spot.x <= tolerance; }) ||
           all([&](const Spot& spot) { return spot.x >= kSide - tolerance; }) ||
           all([&](const Spot& spot) { return spot.z <= tolerance; }) ||
           all([&](const Spot& spot) { return spot.z >= kSide - tolerance; });
}

}  // namespace

bool CityPlacing::overlap(const CityPlace& a, const CityPlace& b) {
    if ((b.middle - a.middle).length() > kReachMetres) {
        return false;
    }
    // Two squares lie apart exactly when a side of one of them parts them.
    return !parts(a, b, kToleranceMetres) && !parts(b, a, kToleranceMetres);
}

bool CityPlacing::is_free(const CityPlace& place, std::span<const CityPlace> others) {
    return std::ranges::none_of(others, [&](const auto& other) { return overlap(place, other); });
}

CityPlace CityPlacing::beside(const CityPlace& city, const wire::WorldPosition& position) {
    const auto [x, z] = things::CityFrame{city}.spot_under(position);
    const auto frame = city.frame();
    const auto middle = city.middle.moved(
        frame.right() * (std::floor(x / kSide) * kSide) + frame.back() * (std::floor(z / kSide) * kSide), 0.0);
    return CityPlace::in(frame.carried_to(middle));
}

std::optional<CityPlace> CityPlacing::offer(const wire::WorldPosition& position,
                                            std::span<const CityPlace> others) {
    const auto place = place_of(position);
    std::optional<CityPlace> nearest;
    auto metres = kReachMetres;
    for (const auto& city : others) {
        const auto [x, z] = things::CityFrame{city}.spot_under(position);
        // How far outside of the city.
        const auto away = std::max(std::abs(x - kSide / 2), std::abs(z - kSide / 2)) - kSide / 2;
        if (away < 0.0) {
            return std::nullopt;
        }
        const auto closed_up = beside(city, position);
        if (away < kSide && (closed_up.middle - place).length() < metres && is_free(closed_up, others)) {
            metres = (closed_up.middle - place).length();
            nearest = closed_up;
        }
    }
    if (nearest) {
        return nearest;
    }
    const auto own = CityPlace::facing_north(position);
    return is_free(own, others) ? std::optional{own} : std::nullopt;
}

}  // namespace vw::land
