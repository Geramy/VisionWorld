#pragma once

#include <VWNature/Planet/LandMaker.hpp>
#include <VWServer/World/WorldRules.hpp>
#include <VWShared/Core/CommandLine.hpp>

#include <cstdint>
#include <optional>

namespace vw::server {

/// Which planet a server runs.
struct PlanetOptions {
    static constexpr const char* kPlanet = "planet";
    /// How far to the east of the start newcomers stand, in metres.
    static constexpr const char* kArriveEast = "arrive-east";
    static constexpr std::uint16_t kFarthestArrival = 10'000;
    /// `directory` is where the planet lies when nobody names one; "" stands for a smooth ball.
    /// Throws std::runtime_error when the files cannot be read.
    [[nodiscard]] static PlanetOptions from(const CommandLine& line, const char* directory = "");

    nature::LandMaker land{};
    /// Where everybody starts who has no other place.
    wire::WorldPosition start = WorldRules{}.spawn;
    std::optional<wire::WorldPosition> arrival{};
};

}  // namespace vw::server
