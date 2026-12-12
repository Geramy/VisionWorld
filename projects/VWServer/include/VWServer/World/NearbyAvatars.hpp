#pragma once

#include <VWServer/World/SessionTable.hpp>

#include <vector>

namespace vw::server {

/// Picks the avatars one player should see.
class NearbyAvatars {
public:
    explicit NearbyAvatars(float view_distance_metres) : view_distance_(view_distance_metres) {}

    /// The viewer first, then everyone in range, nearest first.
    [[nodiscard]] std::vector<wire::AvatarState> seen_by(const PlayerSession& viewer,
                                                         const SessionTable& sessions) const;

private:
    float view_distance_;
};

}  // namespace vw::server
