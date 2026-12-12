#pragma once

#include <VWSchemas/common/Space_generated.h>
#include <VWServer/Land/LandStore.hpp>
#include <VWServer/World/SessionTable.hpp>

#include <functional>
#include <optional>
#include <utility>

namespace vw::server {

/// Finds where someone can stand safely: on dry land that is not steep, that lets
/// them in, and not on top of anybody.
class StandingPlace {
public:
    /// Whether someone may be at a place.
    using MayEnter = std::function<bool(const wire::WorldPosition&)>;

    StandingPlace(LandStore& land, const SessionTable& sessions, MayEnter may_enter)
        : land_(land), sessions_(sessions), may_enter_(std::move(may_enter)) {}

    /// False while the land around `wanted` is being worked out. Nobody can stand there yet.
    [[nodiscard]] static bool is_known(const LandStore& land, const wire::WorldPosition& wanted,
                                       const PlayerSession& who);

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
    MayEnter may_enter_;
};

}  // namespace vw::server
