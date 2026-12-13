#pragma once

#include <VWClient/Render/ShaderTypes.h>
#include <VWClientCore/Weather/SharedSky.hpp>
#include <VWClientCore/World/Scene.hpp>

namespace vw::client {

/// Hands the shared sky to the shaders, which work in metres of `scene`.
class CloudView {
public:
    /// The real time, so that people without a server see the same sky too. Launch
    /// with "-CloudTime 1800000000" to see the sky of another time, in seconds
    /// since 1970.
    [[nodiscard]] static CloudWeather weather_now();

    [[nodiscard]] static VWClouds of(const SharedSky& sky, const Scene& scene);
};

}  // namespace vw::client
