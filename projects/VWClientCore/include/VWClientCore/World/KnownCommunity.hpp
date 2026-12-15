#pragma once

#include <VWClientCore/Chat/ReceivedChat.hpp>
#include <VWClientCore/Files/KnownFiles.hpp>
#include <VWClientCore/Friends/KnownFriends.hpp>
#include <VWClientCore/Inventory/KnownInventory.hpp>
#include <VWClientCore/Look/KnownLooks.hpp>
#include <VWClientCore/Neighbours/KnownNeighbours.hpp>
#include <VWClientCore/Ownership/KnownLand.hpp>
#include <VWClientCore/Scripting/KnownScripts.hpp>
#include <VWClientCore/Things/KnownThings.hpp>
#include <VWClientCore/World/ClosedDoor.hpp>

#include <concepts>

namespace vw::client {

/// All that the server told this player about people, what they have and what they built, and
/// why it does not let the player in.
struct KnownCommunity {
    template <typename Packet>
    static constexpr bool kTakes = std::invocable<KnownLand&, const Packet&> ||
                                   std::invocable<KnownFriends&, const Packet&> ||
                                   std::invocable<ReceivedChat&, const Packet&> ||
                                   std::invocable<KnownLooks&, const Packet&> ||
                                   std::invocable<KnownInventory&, const Packet&> ||
                                   std::invocable<KnownFiles&, const Packet&> ||
                                   std::invocable<ClosedDoor&, const Packet&> ||
                                   std::invocable<KnownNeighbours&, const Packet&> ||
                                   std::invocable<KnownScripts&, const Packet&> ||
                                   std::invocable<KnownThings&, const Packet&>;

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
        give(inventory);
        give(files);
        give(door);
        give(neighbours);
        give(scripts);
        give(things);
    }

    /// A packet that asks for `wish`, with a number that the answer will have.
    [[nodiscard]] auto request_for(const auto& wish) {
        if constexpr (requires { chat.request_for(wish); }) {
            return chat.request_for(wish);
        } else if constexpr (std::same_as<decltype(wish), const vw::inventory::InventoryLook&>) {
            return inventory.look_at(wish);
        } else if constexpr (requires { scripts.request_for(wish); }) {
            return scripts.request_for(wish);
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
    KnownInventory inventory;
    KnownFiles files;
    ClosedDoor door;
    KnownNeighbours neighbours;
    KnownScripts scripts;
    KnownThings things;
};

}  // namespace vw::client
