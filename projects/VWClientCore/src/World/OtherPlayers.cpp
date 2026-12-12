#include <VWClientCore/World/OtherPlayers.hpp>

#include <utility>

namespace vw::client {

void OtherPlayers::joined(PlayerId player, std::string display_name) {
    names_.insert_or_assign(player, std::move(display_name));
}

void OtherPlayers::left(PlayerId player) {
    names_.erase(player);
    in_view_.erase(player);
}

void OtherPlayers::now_in_view(std::span<const wire::AvatarState> avatars, PlayerId self) {
    in_view_.clear();
    for (const auto& avatar : avatars) {
        const PlayerId player{avatar.player_id()};
        if (player != self) {
            in_view_.insert_or_assign(player, avatar);
        }
    }
}

std::string OtherPlayers::name_of(PlayerId player) const {
    const auto found = names_.find(player);
    return found == names_.end() ? std::string{} : found->second;
}

}  // namespace vw::client
