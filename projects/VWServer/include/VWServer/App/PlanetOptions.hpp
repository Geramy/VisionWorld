#pragma once

#include <VWNature/Planet/LandMaker.hpp>
#include <VWServer/World/WorldRules.hpp>
#include <VWShared/Core/CommandLine.hpp>

namespace vw::server {

/// Which planet a server runs.
struct PlanetOptions {
    static constexpr const char* kPlanet = "planet";
    /// `directory` is where the planet lies when nobody names one; "" stands for a smooth ball.
    /// Throws std::runtime_error when the files cannot be read.
    [[nodiscard]] static PlanetOptions from(const CommandLine& line, const char* directory = "");

    nature::LandMaker land{};
    /// Where everybody starts who has no other place.
    wire::WorldPosition start = WorldRules{}.spawn;
};

}  // namespace vw::server
