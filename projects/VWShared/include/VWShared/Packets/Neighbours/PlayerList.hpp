#pragma once

#include <VWSchemas/neighbours/Neighbours_generated.h>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Neighbours/Neighbour.hpp>
#include <VWShared/Packets/Core/StructPayload.hpp>

#include <cstdint>
#include <optional>
#include <vector>

namespace vw::packets {

/// Some of a player's neighbours, as packets have them at their end.
struct PlayerList {
    using Entry = StructPayload<wire::NeighbourEntry>;

    [[nodiscard]] static std::optional<std::vector<PlayerId>> read(ByteView bytes) {
        constexpr auto kSize = sizeof(wire::NeighbourEntry);
        if (bytes.size() % kSize != 0 || bytes.size() > net::Neighbour::kMost * kSize) {
            return std::nullopt;
        }
        std::vector<PlayerId> players;
        for (; !bytes.empty(); bytes = bytes.subspan(kSize)) {
            players.push_back(PlayerId{Entry::read_front(bytes)->player_id()});
        }
        return players;
    }

    static void append(const auto& players, ByteBuffer& out) {
        for (const auto player : players) {
            Entry::append(wire::NeighbourEntry{static_cast<std::uint64_t>(player)}, out);
        }
    }
};

}  // namespace vw::packets
