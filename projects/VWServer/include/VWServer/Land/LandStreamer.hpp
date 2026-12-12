#pragma once

#include <VWServer/Land/LandOverviews.hpp>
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
          overviews_(store),
          bytes_per_tick_(rules.land_bytes_per_second / rules.tick_rate_hz),
          new_chunks_per_tick_(rules.new_land_per_tick) {}

    /// The answer comes once the player has the land around them.
    void ask(const PlayerSession& player, const packets::VWLandOverviewRequestPacket& question);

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
        if (view.has_moved()) {
            store_.generator().prepare_around(player.avatar().position());
        }
        for (const auto& chunk : view.take_left_behind()) {
            transport.send(player.peer(), packets::VWTerrainGonePacket{chunk});
        }
        view.earn(static_cast<std::int64_t>(bytes_per_tick_));
        while (view.has_credit() && transport.unsent_bytes(player.peer()) < kMaxWaitingBytes) {
            const auto id = view.next(store_);
            if (!id) {
                answer(transport, player, view);
                return;
            }
            if (!store_.is_ready(*id) || !may_make_unless(store_.has_ready(*id))) {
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

    template <typename Transport>
    void answer(net::ITransport<Transport>& transport, const PlayerSession& player,
                LandView& view) {
        if (!view.question()) {
            return;
        }
        const auto& tile = view.question()->tile();
        const auto has_news = tile.is_valid() &&
                              overviews_.version_of(tile) != view.question()->known_version();
        if (has_news &&
            (!overviews_.is_ready(tile) || !may_make_unless(overviews_.has_ready(tile)))) {
            return;
        }
        const auto packet =
            has_news ? overviews_.get(tile) : packets::VWLandOverviewPacket{tile};
        if (transport.send(player.peer(), packet)) {
            view.spend(packet.packed_size());
            view.answered();
        }
    }

    /// False when land would have to be made and this tick has made enough.
    [[nodiscard]] bool may_make_unless(bool is_ready);
    [[nodiscard]] LandView& view_of(const PlayerSession& player);

    LandStore& store_;
    LandOverviews overviews_;
    std::size_t bytes_per_tick_;
    std::size_t new_chunks_per_tick_;
    std::size_t new_chunks_left_ = 0;
    std::size_t turn_ = 0;
    /// By the slot of the player.
    std::vector<LandView> views_;
};

}  // namespace vw::server
