#pragma once

#include <VWClientCore/Chat/ChatLink.hpp>
#include <VWClientCore/Neighbours/NeighbourLink.hpp>
#include <VWClientCore/World/WorldClient.hpp>
#include <VWShared/Packets/Voice/VWVoiceStatePacket.hpp>

#include <optional>
#include <set>
#include <utility>
#include <vector>

namespace vw::client {

/// The network thread's end of a `NeighbourLink`, for one visit.
class NeighbourErrand {
public:
    /// The chat knows whom the player has muted. Both must outlive this.
    NeighbourErrand(NeighbourLink& link, ChatLink& chat) : link_(link), chat_(chat) {}
    NeighbourErrand(const NeighbourErrand&) = delete;
    NeighbourErrand& operator=(const NeighbourErrand&) = delete;

    ~NeighbourErrand() {
        link_.neighbours.publish({});
        link_.keeps_private = false;
        link_.is_in_world = false;
    }

    /// Call it after the client has received.
    template <typename Transport>
    void run(WorldClient<Transport>& client) {
        if (!client.is_joined()) {
            return;
        }
        const auto [transport, server] = client.way_to_server();
        link_.keeps_private = transport.keeps_private(server);
        link_.is_in_world = true;
        State state{.is_microphone_on = link_.is_microphone_on && link_.keeps_private,
                    .takes_voices = link_.keeps_private && !link_.mutes.is_everybody_muted(),
                    .muted = muted_};
        if (state != told_) {
            told_ = state;
            client.tell(packets::VWVoiceStatePacket{std::move(state)});
        }
        // Straight to the other device. Where that fails, the server passes on voices.
        while (auto frame = link_.to_neighbours.take()) {
            if (!transport.send_straight(frame->first, frame->second) &&
                packets::VWPassOnPacket::carries(frame->second)) {
                client.tell(packets::VWPassOnPacket{frame->first, std::move(frame->second)});
            }
        }
        transport.poll_straight([this](PlayerId from, ByteView frame) {
            static_cast<void>(link_.from_neighbours.post({from, {frame.begin(), frame.end()}}));
        });
        auto& known = client.known();
        if (auto news = known.neighbours.take_news()) {
            neighbours_ = *news;
            link_.neighbours.publish(*std::move(news));
        }
        for (const auto& passed_on : known.neighbours.take_frames()) {
            static_cast<void>(link_.from_neighbours.post({passed_on.player(), passed_on.frame()}));
        }
        mute(known.land);
    }

private:
    using State = packets::VWVoiceStatePacket::State;

    void mute(const KnownLand& land) {
        auto muted = chat_.with_log([&](const ChatLog& log) {
            std::set<PlayerId> players;
            for (const auto player : neighbours_) {
                const auto person = land.person_of(player);
                if (link_.mutes.is_muted(player) || (person && log.is_muted(*person))) {
                    players.insert(player);
                }
            }
            return players;
        });
        if (muted != muted_) {
            muted_ = muted;
            link_.muted.publish(std::move(muted));
        }
    }

    NeighbourLink& link_;
    ChatLink& chat_;
    /// Empty before the server knows that this app has voices at all.
    std::optional<State> told_;
    std::vector<PlayerId> neighbours_;
    std::set<PlayerId> muted_;
};

}  // namespace vw::client
