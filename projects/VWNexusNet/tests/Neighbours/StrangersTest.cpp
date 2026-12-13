#include "../Group/RunningServer.hpp"
#include "../Group/TestWorld.hpp"

#include <VWClientCore/Neighbours/NeighbourErrand.hpp>
#include <VWNexusNet/Group/GroupLookup.hpp>
#include <VWNexusNet/Group/WorldDoor.hpp>
#include <VWServer/World/WorldServer.hpp>
#include <VWShared/Packets/Voice/VWVoicePacket.hpp>

#include <optional>
#include <vector>

namespace vw::nexus {
namespace {

using namespace std::chrono_literals;

/// Two players side by side who are no friends, in a whole world, and real tunnels between all.
class StrangersTest : public test::TestWorld {
protected:
    struct Player {
        Player(Device& device, NexusTransport opened)
            : sdk(device.client()), transport(std::move(opened)) {
            link.is_microphone_on = true;
        }

        void live() {
            client.receive();
            errand.run(client);
            transport.flush();
            while (const auto frame = link.from_neighbours.take()) {
                heard.push_back(frame->second);
            }
            if (const auto* news = link.neighbours.take()) {
                neighbours = *news;
            }
        }
        void say(const ByteBuffer& voice) {
            if (!neighbours.empty()) {
                static_cast<void>(link.to_neighbours.post({neighbours.front(), voice}));
            }
        }

        lnsdk::LemonadeNexusClient& sdk;
        NexusTransport transport;
        client::WorldClient<NexusTransport> client{transport, NexusTransport::kServer};
        client::NeighbourLink link;
        client::ChatLink chat;
        client::NeighbourErrand errand{link, chat};
        std::vector<PlayerId> neighbours;
        std::vector<ByteBuffer> heard;
    };

    void open() {
        static_cast<void>(world_.client());
        door_.emplace(NexusTransport::listen(
            world_.session.join(), WorldDoor::kWorldPort, 4,
            std::make_shared<WorldBadge>(
                world_.identity,
                keeper_.answer({KeeperRequest::Wish::WorldCertificate, world_.key().bytes()}))));
        {
            const test::RunningServer serving{*door_};
            for (const auto* name : {"ann", "bob"}) {
                auto& device = join_as(name);
                ASSERT_TRUE(device.client()
                                .accept_invite(keeper_.answer({KeeperRequest::Wish::PlayerCode}))
                                .ok);
                players_.emplace_back(
                    device, NexusTransport::connect(device.session.join(), address_of_world(),
                                                    WorldDoor::kWorldPort,
                                                    {owner_.key(), device.session.device_key()},
                                                    kTimeout));
            }
        }
        server_.emplace(*door_, server::WorldRules{});
        for (auto& player : players_) {
            player.client.join("Player");
        }
        ASSERT_TRUE(eventually([&] {
            live();
            return !players_.front().neighbours.empty() && !players_.back().neighbours.empty();
        }));
    }
    TunnelAddress address_of_world() {
        const auto group = GroupLookup::owned_by(owner_.client(), owner_.key());
        for (const auto& other : owner_.client().get_group_devices(group.value()).value) {
            if (PublicKey::parse(other.mgmt_pubkey) == world_.key()) {
                return TunnelAddress::parse(other.tunnel_ip).value();
            }
        }
        throw std::runtime_error("no world in the group");
    }

    void live() {
        server_->step(std::chrono::steady_clock::now());
        door_->flush();
        for (auto& player : players_) {
            player.live();
        }
    }
    void talk(std::chrono::milliseconds time) {
        for (const auto end = std::chrono::steady_clock::now() + time;
             std::chrono::steady_clock::now() < end; std::this_thread::sleep_for(20ms)) {
            players_.front().say(voice_);
            live();
        }
    }

    const ByteBuffer voice_ =
        packets::VWVoicePacket{wire::VoiceFrame{1, 1, 1}, ByteBuffer(40)}.to_frame();
    std::optional<NexusTransport> door_;
    std::optional<server::WorldServer<NexusTransport>> server_;
    std::list<Player> players_;
};

TEST_F(StrangersTest, HearEachOtherAndLearnNoKeyAndNoAddress) {
    open();
    talk(5s);
    EXPECT_FALSE(players_.back().heard.empty()) << "the server passes voices on";
    for (auto& player : players_) {
        EXPECT_TRUE(player.sdk.get_introduced_peers().empty());
        // The network lists the world and its owner, and no other player.
        for (const auto& peer : player.sdk.get_mesh_peers()) {
            const auto key = PublicKey::parse(peer.mgmt_pubkey);
            EXPECT_TRUE(key == world_.key() || key == owner_.key()) << peer.mgmt_pubkey;
        }
    }
}

}  // namespace
}  // namespace vw::nexus
