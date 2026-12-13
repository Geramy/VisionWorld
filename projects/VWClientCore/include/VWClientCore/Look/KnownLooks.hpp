#pragma once

#include <VWShared/Avatar/AvatarLook.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Packets/Looks/VWPlayerLookPacket.hpp>
#include <VWShared/Packets/Session/VWPlayerJoinedPacket.hpp>
#include <VWShared/Packets/Session/VWPlayerLeftPacket.hpp>

#include <map>
#include <memory>

namespace vw::client {

/// How everyone looks, as far as the server has said it.
class KnownLooks {
public:
    using Look = std::shared_ptr<const avatar::AvatarLook>;

    void operator()(const packets::VWPlayerLookPacket& packet) {
        looks_[packet.player()] = packet.look();
    }
    void operator()(const packets::VWPlayerJoinedPacket& packet) { looks_.erase(packet.player()); }
    void operator()(const packets::VWPlayerLeftPacket& packet) { looks_.erase(packet.player()); }

    /// Null for someone who has not chosen.
    [[nodiscard]] Look of(PlayerId player) const {
        const auto found = looks_.find(player);
        return found == looks_.end() ? nullptr : found->second;
    }
    /// The server has spoken about this player, even if only to say that they never chose.
    [[nodiscard]] bool knows(PlayerId player) const { return looks_.contains(player); }

private:
    std::map<PlayerId, Look> looks_;
};

}  // namespace vw::client
