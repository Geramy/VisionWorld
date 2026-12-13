#pragma once

#include <VWClientCore/Chat/ReceivedChat.hpp>
#include <VWClientCore/Friends/KnownFriends.hpp>
#include <VWClientCore/Look/KnownLooks.hpp>
#include <VWClientCore/Ownership/KnownLand.hpp>

#include <concepts>

namespace vw::client {

/// All that the server told this player about people and what they own.
struct KnownCommunity {
    template <typename Packet>
    static constexpr bool kTakes = std::invocable<KnownLand&, const Packet&> ||
                                   std::invocable<KnownFriends&, const Packet&> ||
                                   std::invocable<ReceivedChat&, const Packet&> ||
                                   std::invocable<KnownLooks&, const Packet&>;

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
        give(chat);
        give(looks);
    }

    /// A packet that asks for `wish`, with a number that the answer will have.
    [[nodiscard]] auto request_for(const auto& wish) {
        if constexpr (std::same_as<decltype(wish), const ChatDraft&>) {
            return chat.request_for(wish);
        } else {
            return land.request_for(wish);
        }
    }

    [[nodiscard]] bool has_blocked(PlayerId player) const {
        const auto person = land.person_of(player);
        return person && friends.has_blocked(*person);
    }

    KnownLand land;
    KnownFriends friends;
    ReceivedChat chat;
    KnownLooks looks;
};

}  // namespace vw::client
