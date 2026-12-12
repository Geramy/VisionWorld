#pragma once

#include <VWSchemas/common/Space_generated.h>
#include <VWShared/Packets/Core/FrameLimits.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>

namespace vw::server {

/// The settings of one world.
struct WorldRules {
    std::uint16_t tick_rate_hz = 30;
    wire::WorldPosition spawn{0, 0, wire::Vec3{512.0F, 0.0F, 512.0F}};

    /// For a life-size avatar. A giant is faster by its scale.
    float max_speed_mps = 60.0F;

    /// Extra distance allowed per move for network jitter.
    float move_slack_metres = 0.5F;

    float view_distance_metres = 256.0F;

    /// What avatars may cost each player, in bytes of datagrams. 30 times a second
    /// this is 67 kB/s.
    std::size_t avatar_bytes_per_tick = 2 * packets::kMaxDatagramBytes;
    std::chrono::seconds idle_timeout{15};
};

}  // namespace vw::server
