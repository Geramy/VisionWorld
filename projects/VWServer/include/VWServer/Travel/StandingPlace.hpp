#pragma once

#include <VWSchemas/common/Space_generated.h>
#include <VWServer/Land/LandStore.hpp>
#include <VWServer/World/CrowdMap.hpp>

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

    /// What people of life size keep between each other.
    static constexpr float kRoomMetres = 1.5F;
    /// How far to look around a place that someone chose, and around the start, where a
    /// whole crowd arrives. Both for a life-size person.
    static constexpr float kFewSteps = 10.0F;
    static constexpr float kCrowdMetres = 30.0F;

    StandingPlace(const LandStore& land, const CrowdMap& crowd, MayEnter may_enter)
        : land_(land), crowd_(crowd), may_enter_(std::move(may_enter)) {}

    /// False while the land within `reach` metres is being worked out. Nobody can stand there
    /// yet.
    [[nodiscard]] static bool is_known(const LandStore& land, const wire::WorldPosition& wanted,
                                       const PlayerSession& who, float reach);

    /// On the ground at `wanted`, or else as near to it as possible. `who` is the one to
    /// stand there. Empty when there is nothing within `reach` metres.
    [[nodiscard]] std::optional<wire::WorldPosition> near(const wire::WorldPosition& wanted,
                                                          const PlayerSession& who, float reach);

private:
    /// On the ground below or above `place`, when one can stand there.
    [[nodiscard]] std::optional<wire::WorldPosition> at(const wire::WorldPosition& place,
                                                        const PlayerSession& who);
    [[nodiscard]] bool is_steep(const wire::WorldPosition& ground, float step);
    [[nodiscard]] bool is_taken(const wire::WorldPosition& place, const PlayerSession& who) const;

    const LandStore& land_;
    const CrowdMap& crowd_;
    MayEnter may_enter_;
};

}  // namespace vw::server
