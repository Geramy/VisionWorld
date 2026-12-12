#pragma once

#include <VWShared/Weather/CloudWeather.hpp>

#include <optional>

namespace vw::bot {

/// Finds out whether two players see the same clouds.
class SkyCheck {
public:
    /// Nobody can tell so small a difference in a cloud a kilometre away.
    static constexpr double kMaxMetresApart = 2.0;

    /// How far apart the same cloud is in both skies, at worst. Endless when one
    /// does not know its sky or it has other clouds.
    [[nodiscard]] static double metres_apart(const std::optional<CloudWeather>& a,
                                             const std::optional<CloudWeather>& b);
};

}  // namespace vw::bot
