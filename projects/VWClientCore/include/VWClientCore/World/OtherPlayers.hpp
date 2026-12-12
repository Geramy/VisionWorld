#pragma once

#include <VWSchemas/movement/Avatars_generated.h>
#include <VWShared/Core/Ids.hpp>

#include <map>
#include <span>
#include <string>

namespace vw::client {

/// Everyone else this player has been told about.
class OtherPlayers {
public:
    void joined(PlayerId player, std::string display_name);
    void left(PlayerId player);

    /// Replaces who is in view. `self` is left out.
    void now_in_view(std::span<const wire::AvatarState> avatars, PlayerId self);

    /// Empty when the player is unknown.
    [[nodiscard]] std::string name_of(PlayerId player) const;
    [[nodiscard]] const std::map<PlayerId, wire::AvatarState>& in_view() const { return in_view_; }

private:
    std::map<PlayerId, std::string> names_;
    std::map<PlayerId, wire::AvatarState> in_view_;
};

}  // namespace vw::client
