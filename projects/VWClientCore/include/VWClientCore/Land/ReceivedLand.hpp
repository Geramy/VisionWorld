#pragma once

#include <VWShared/Packets/Terrain/VWTerrainChunkPacket.hpp>
#include <VWShared/Packets/Terrain/VWTerrainGonePacket.hpp>
#include <VWShared/Terrain/TerrainMap.hpp>

#include <cstdint>

namespace vw::client {

/// The land around the player, as far as it has arrived.
class ReceivedLand {
public:
    void operator()(const packets::VWTerrainChunkPacket& packet) {
        const auto known = land_.find(packet.chunk()->id());
        if (known && known->version() == packet.chunk()->version()) {
            ++repeated_count_;
        }
        land_.put(packet.chunk());
        ++change_count_;
    }

    void operator()(const packets::VWTerrainGonePacket& packet) {
        land_.remove(packet.chunk());
        ++change_count_;
    }

    [[nodiscard]] const TerrainMap& land() const { return land_; }
    /// Grows with every change to land().
    [[nodiscard]] std::uint64_t change_count() const { return change_count_; }
    /// Chunks sent again although nothing about them had changed.
    [[nodiscard]] std::uint32_t repeated_count() const { return repeated_count_; }

private:
    TerrainMap land_;
    std::uint64_t change_count_ = 0;
    std::uint32_t repeated_count_ = 0;
};

}  // namespace vw::client
