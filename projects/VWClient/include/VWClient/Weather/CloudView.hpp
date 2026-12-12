#pragma once

#include <VWClient/Render/ShaderTypes.h>
#include <VWClientCore/Weather/SharedSky.hpp>

namespace vw::client {

/// Hands the shared sky to the shaders, which work in metres from `origin`.
class CloudView {
public:
    /// The real time, so that people without a server see the same sky too. Launch
    /// with "-CloudTime 1800000000" to see the sky of another time, in seconds
    /// since 1970.
    [[nodiscard]] static CloudWeather weather_now();

    [[nodiscard]] static VWClouds of(const SharedSky& sky, const wire::WorldPosition& origin);
};

}  // namespace vw::client
