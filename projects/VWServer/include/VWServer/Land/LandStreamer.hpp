#pragma once

#include <VWServer/Land/LandStore.hpp>
#include <VWServer/Land/LandView.hpp>
#include <VWServer/World/SessionTable.hpp>
#include <VWServer/World/WorldRules.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Terrain/VWTerrainGonePacket.hpp>

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <vector>

namespace vw::server {

/// Sends every player the land around them, the nearest first and no faster than
/// allowed.
class LandStreamer {
public:
    LandStreamer(const WorldRules& rules, LandStore& store)
        : store_(store),
          bytes_per_tick_(rules.land_bytes_per_second / rules.tick_rate_hz),
          new_chunks_per_tick_(rules.new_land_per_tick) {}

    /// One tick.
    template <typename Transport>
    void stream(net::ITransport<Transport>& transport, const SessionTable& sessions) {
        new_chunks_left_ = new_chunks_per_tick_;
        // A different player goes first each time, as making land is rationed.
        const auto start = sessions.size() == 0 ? 0 : turn_++ % sessions.size();
        const auto first = std::next(sessions.begin(), static_cast<std::ptrdiff_t>(start));
        for (auto entry = first; entry != sessions.end(); ++entry) {
            stream_to(transport, entry->second);
        }
        for (auto entry = sessions.begin(); entry != first; ++entry) {
            stream_to(transport, entry->second);
        }
    }

private:
    /// More than this waiting means that the player's connection is slow. Anything
    /// else sent to them would have to wait behind it.
    static constexpr std::size_t kMaxWaitingBytes = std::size_t{32} * 1024;

    template <typename Transport>
    void stream_to(net::ITransport<Transport>& transport, const PlayerSession& player) {
        auto& view = view_of(player);
        view.look_from(player, store_);
        for (const auto& chunk : view.take_left_behind()) {
            transport.send(player.peer(), packets::VWTerrainGonePacket{chunk});
        }
        view.earn(static_cast<std::int64_t>(bytes_per_tick_));
        while (view.has_credit() && transport.unsent_bytes(player.peer()) < kMaxWaitingBytes) {
            const auto id = view.next(store_);
            if (!id || !may_use(*id)) {
                return;
            }
            const auto& packet = store_.get(*id);
            if (!transport.send(player.peer(), packet)) {
                return;
            }
            view.sent(*packet.chunk());
            view.spend(packet.packed_size());
        }
    }

    /// False when the chunk would have to be made and this tick has made enough.
    [[nodiscard]] bool may_use(const TerrainChunkId& id);
    [[nodiscard]] LandView& view_of(const PlayerSession& player);

    LandStore& store_;
    std::size_t bytes_per_tick_;
    std::size_t new_chunks_per_tick_;
    std::size_t new_chunks_left_ = 0;
    std::size_t turn_ = 0;
    /// By the slot of the player.
    std::vector<LandView> views_;
};

}  // namespace vw::server
