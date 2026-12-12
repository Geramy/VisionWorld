#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Friends/Openness.hpp>

#include <cstdint>
#include <optional>
#include <string>

namespace vw::land {

/// Values are part of the protocol: never reuse or renumber one.
enum class FriendState : std::uint8_t { Friends = 0, TheyAsked = 1, YouAsked = 2 };

/// A friend of a player, or someone who may become one, as the player is told.
struct OwnFriend {
    [[nodiscard]] bool operator==(const OwnFriend&) const = default;

    PersonId person{};
    std::string name;
    FriendState state = FriendState::Friends;
    /// What the player lets them see. Empty for what all friends get.
    std::optional<Openness> openness;
};

}  // namespace vw::land
