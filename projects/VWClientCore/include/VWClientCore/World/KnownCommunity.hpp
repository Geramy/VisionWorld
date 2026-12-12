#pragma once

#include <VWClientCore/Friends/KnownFriends.hpp>
#include <VWClientCore/Ownership/KnownLand.hpp>

#include <concepts>

namespace vw::client {

/// All that the server told this player about people and what they own.
struct KnownCommunity {
    template <typename Packet>
    static constexpr bool kTakes = std::invocable<KnownLand&, const Packet&> ||
                                   std::invocable<KnownFriends&, const Packet&>;

    /// Gives a packet to each part that can use it.
    template <typename Packet>
        requires kTakes<Packet>
    void operator()(const Packet& packet) {
        const auto give = [&](auto& part) {
            if constexpr (std::invocable<decltype(part), const Packet&>) {
                part(packet);
            }
        };
        give(land);
        give(friends);
    }

    [[nodiscard]] bool has_blocked(PlayerId player) const {
        const auto person = land.person_of(player);
        return person && friends.has_blocked(*person);
    }

    KnownLand land;
    KnownFriends friends;
};

}  // namespace vw::client
