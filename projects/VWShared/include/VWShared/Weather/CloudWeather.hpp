#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace vw {

/// Metres that a layer of clouds has moved, and how fast it goes.
struct CloudLayer {
    double drift_x = 0.0;
    double drift_z = 0.0;
    float wind_x = 0.0F;
    float wind_z = 0.0F;
};

/// The state of the sky. Everyone who has the same one sees the same clouds: what
/// is at a place follows from it and the place alone. It says how far the clouds
/// have come, not only how fast they go, so a change of wind moves nothing.
struct CloudWeather {
    static constexpr std::size_t kLayers = 2;
    /// The clouds repeat after this many metres and this much change, so numbers
    /// stay small however long a world runs.
    static constexpr double kDriftPeriodMetres = 65536.0;
    static constexpr double kChangePeriod = 64.0;
    static constexpr float kMaxWindMetresPerSecond = 100.0F;
    static constexpr float kMaxChangePerSecond = 1.0F;

    /// The weather where nobody says otherwise, at a time in seconds since 1970.
    [[nodiscard]] static CloudWeather standard_at(double unix_seconds);

    void advance(double seconds);

    /// For weather that came from elsewhere: every number is finite and in range.
    [[nodiscard]] bool is_valid() const;

    std::uint32_t seed = 1;
    /// From 0, a clear sky, to 1, overcast.
    float cover = 0.45F;
    /// The low clouds, then the high ones.
    std::array<CloudLayer, kLayers> layers{};
    /// How far the clouds have grown, faded and changed shape. After 1 the larger
    /// ones have become others.
    double change = 0.0;
    float change_per_second = 0.0F;
};

}  // namespace vw
