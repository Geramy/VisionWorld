#pragma once

#include <VWShared/Land/CityPlace.hpp>

#include <optional>
#include <span>

namespace vw::land {

/// The rule for where people may found a city, and the only place that knows it: anywhere on
/// the planet, as long as it does not lie on another one. Beside a city the new one closes up
/// to it without a gap, so that streets can go on; elsewhere it looks north, with the founder
/// in its middle.
class CityPlacing {
public:
    /// Cities whose middles are further away than this have nothing to do with each other.
    static constexpr double kReachMetres = 2.0 * 1.5 * CityPlace::kSizeMetres;

    /// The square that somebody at `position` can have. `others` are all cities whose middles
    /// lie within kReachMetres of it. Empty when there is no room, also inside of a city.
    [[nodiscard]] static std::optional<CityPlace> offer(const wire::WorldPosition& position,
                                                        std::span<const CityPlace> others);

    /// Whether two cities lie on the same ground. Those that close up do not.
    [[nodiscard]] static bool overlap(const CityPlace& a, const CityPlace& b);
    [[nodiscard]] static bool is_free(const CityPlace& place, std::span<const CityPlace> others);

private:
    /// Rounding and the bend of the planet leave less than this between two that close up.
    static constexpr double kToleranceMetres = 0.01;

    [[nodiscard]] static CityPlace beside(const CityPlace& city, const wire::WorldPosition& position);
};

}  // namespace vw::land
