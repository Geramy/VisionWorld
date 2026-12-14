#pragma once

#include <VWClientCore/World/HeldPose.hpp>
#include <VWClientCore/World/Sighting.hpp>
#include <VWSchemas/movement/Avatars_generated.h>
#include <VWShared/Avatar/AvatarLook.hpp>
#include <VWShared/Core/CompanionRole.hpp>
#include <VWShared/Core/Ids.hpp>

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace vw::client {

/// The other players at one moment of the server's time.
struct AvatarSnapshot {
    /// Changes with every connection. Times from different visits do not compare.
    std::uint32_t visit = 0;
    std::uint32_t server_tick = 0;
    std::uint16_t tick_rate_hz = 0;
    /// Where the server put the player at the beginning of this visit.
    wire::WorldPosition start{};
    /// Everyone in view, where they should be by now.
    std::vector<wire::AvatarState> avatars{};
    /// What each of them is called, in the same order.
    std::vector<std::string> names{};
    /// What each of them looks like, in the same order. Null for those who have not chosen.
    std::vector<std::shared_ptr<const avatar::AvatarLook>> looks{};
    /// Those whom the player blocked. They have neither names nor looks here.
    std::set<PlayerId> blocked{};
    /// Where they truly were in the last moments, so that a lost snapshot loses nothing.
    std::vector<Sighting> sightings{};
    /// How some of them held their heads and hands, in the same way.
    std::vector<HeldPose> held{};
    /// Which way to look at the beginning of this visit, as in AvatarState. Empty after a
    /// travel, which leaves that as it was.
    std::optional<float> start_yaw{};
    /// The player themselves, who is not among the avatars.
    PlayerId me{};
    std::map<PlayerId, CompanionRole> companions{};
};

}  // namespace vw::client
