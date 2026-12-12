#pragma once

#include <VWSchemas/common/Space_generated.h>
#include <VWServer/Land/LandStore.hpp>
#include <VWServer/World/SessionTable.hpp>

#include <optional>

namespace vw::server {

/// Finds where someone can stand safely: on dry land that is not steep, and not on top
/// of anybody.
class StandingPlace {
public:
    StandingPlace(LandStore& land, const SessionTable& sessions)
        : land_(land), sessions_(sessions) {}

    /// On the ground at `wanted`, or else as near to it as possible. `who` is the one to
    /// stand there. Empty when there is nothing within a few steps.
    [[nodiscard]] std::optional<wire::WorldPosition> near(const wire::WorldPosition& wanted,
                                                          const PlayerSession& who);

private:
    /// On the ground below or above `place`, when one can stand there.
    [[nodiscard]] std::optional<wire::WorldPosition> at(const wire::WorldPosition& place,
                                                        const PlayerSession& who);
    [[nodiscard]] bool is_steep(const wire::WorldPosition& ground, float step);
    [[nodiscard]] bool is_taken(const wire::WorldPosition& ground, const PlayerSession& who) const;

    LandStore& land_;
    const SessionTable& sessions_;
};

}  // namespace vw::server
