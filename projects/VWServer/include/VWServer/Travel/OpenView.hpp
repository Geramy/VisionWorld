#pragma once

#include <VWServer/Land/LandStore.hpp>
#include <VWServer/World/CrowdMap.hpp>

namespace vw::server {

/// Finds which way a newcomer looks first: over open land and not into somebody's back.
class OpenView {
public:
    OpenView(const LandStore& land, const CrowdMap& crowd) : land_(land), crowd_(crowd) {}

    /// As a yaw, like that of an avatar: 0 is towards -z, and it grows to the left.
    [[nodiscard]] float from(const PlayerSession& who) const;

private:
    /// How steeply one looks up at the land that way. Less than 0 means down.
    [[nodiscard]] float rise(const wire::WorldPosition& eye, const wire::Vec3& way) const;

    const LandStore& land_;
    const CrowdMap& crowd_;
};

}  // namespace vw::server
