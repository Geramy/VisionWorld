#include "../Group/RunningServer.hpp"
#include "../Group/TestWorld.hpp"

#include <VWNexusNet/Group/GroupLookup.hpp>
#include <VWNexusNet/Group/WorldDoor.hpp>

#include <iostream>
#include <iterator>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace vw::nexus {
namespace {

using Wish = KeeperRequest::Wish;
using namespace std::chrono_literals;

/// Two players who may reach the server and not each other, until the server introduces
/// them. Their tunnels are real.
class IntroductionTest : public test::TestWorld {
protected:
    static constexpr PlayerId kAnn{11};
    static constexpr PlayerId kBob{12};

    IntroductionTest() {
        static_cast<void>(world_.client());
        world_door_.emplace(NexusTransport::listen(
            world_.session.join(), WorldDoor::kWorldPort, 4,
            std::make_shared<WorldBadge>(
                world_.identity,
                keeper_.answer({Wish::WorldCertificate, world_.key().bytes()}))));
        const test::RunningServer serving{*world_door_};
        ann_.emplace(visit("ann"));
        bob_.emplace(visit("bob"));
    }

    NexusTransport visit(const std::string& name) {
        auto& player = join_as(name);
        EXPECT_TRUE(player.client().accept_invite(keeper_.answer({Wish::PlayerCode})).ok);
        return NexusTransport::connect(player.session.join(), address_of_world(),
                                       WorldDoor::kWorldPort,
                                       {owner_.key(), player.session.device_key()}, kTimeout);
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

    [[nodiscard]] lnsdk::LemonadeNexusClient& device(const std::string& name) {
        return (name == "ann" ? *std::prev(devices_.end(), 2) : devices_.back()).client();
    }

    void introduce() {
        peers_ = world_door_->take_arrived();
        ASSERT_EQ(peers_.size(), 2U);
        const net::Acquaintance ann{kAnn, peers_[0]};
        const net::Acquaintance bob{kBob, peers_[1]};
        // Nexus may not have told the server yet where they are.
        ASSERT_TRUE(eventually([&] {
            return world_door_->introduce(ann.peer, std::span{&bob, 1}) &&
                   world_door_->introduce(bob.peer, std::span{&ann, 1});
        }));
        ASSERT_TRUE(eventually([&] {
            live();
            return device("ann").get_introduced_peers().size() == 1 &&
                   device("bob").get_introduced_peers().size() == 1;
        }));
    }

    /// Everybody reads what has come.
    void live() {
        const auto ignore = [](PeerId, packets::Channel, ByteView) {};
        world_door_->poll(ignore);
        world_door_->flush();
        ann_->poll(ignore);
        bob_->poll(ignore);
        ann_->poll_straight([&](PlayerId from, ByteView frame) {
            at_ann_.emplace_back(from, ByteBuffer{frame.begin(), frame.end()});
        });
        bob_->poll_straight([&](PlayerId from, ByteView frame) {
            at_bob_.emplace_back(from, ByteBuffer{frame.begin(), frame.end()});
        });
    }

    std::optional<NexusTransport> world_door_;
    std::optional<NexusTransport> ann_;
    std::optional<NexusTransport> bob_;
    std::vector<PeerId> peers_;
    std::vector<std::pair<PlayerId, ByteBuffer>> at_ann_;
    std::vector<std::pair<PlayerId, ByteBuffer>> at_bob_;
    const ByteBuffer frame_{std::byte{0x30}, std::byte{1}, std::byte{2}};
};

TEST_F(IntroductionTest, TheDevicesThenMeetWithoutTheServer) {
    live();
    EXPECT_FALSE(ann_->send_straight(kBob, frame_)) << "nobody introduced them";
    introduce();
    ASSERT_TRUE(eventually([&] {
        live();
        return ann_->send_straight(kBob, frame_) && bob_->send_straight(kAnn, frame_);
    }));
    ASSERT_TRUE(eventually([&] {
        live();
        return !at_ann_.empty() && !at_bob_.empty();
    }));
    EXPECT_EQ(at_bob_.front(), (std::pair{kAnn, frame_}));
    EXPECT_EQ(at_ann_.front(), (std::pair{kBob, frame_}));
    const auto path = device("ann").get_introduced_peers().front().path;
    EXPECT_TRUE(path == "direct" || path == "lan" || path.empty()) << path;
    EXPECT_FALSE(ann_->send_straight(PlayerId{99}, frame_));
}

TEST_F(IntroductionTest, WhoIsNoNeighbourAnyMoreIsCutOff) {
    introduce();
    ASSERT_TRUE(eventually([&] {
        live();
        return ann_->send_straight(kBob, frame_);
    }));
    // Ann blocks Bob, whose device is not told yet.
    ASSERT_TRUE(world_door_->introduce(peers_[0], {}));
    ASSERT_TRUE(eventually([&] {
        live();
        return !ann_->send_straight(kBob, frame_);
    }));
    ASSERT_TRUE(eventually([&] {
        live();
        return !bob_->send_straight(kAnn, frame_);
    }));
    // The tunnel follows on a thread of its own.
    const auto cut_at = std::chrono::steady_clock::now();
    EXPECT_TRUE(eventually([&] { return device("ann").get_introduced_peers().empty(); }));
    std::cout << "the tunnel follows after "
              << std::chrono::duration<double>{std::chrono::steady_clock::now() - cut_at} << '\n';
}

// Else the session would not wake its tunnel after a sleep, see NexusSession::go_on().
TEST_F(IntroductionTest, NothingHoldsTheNetworkAfterAVisit) {
    auto& session = std::prev(devices_.end(), 2)->session;
    const auto during = session.join().use_count();
    introduce();
    EXPECT_GT(session.join().use_count(), during) << "the link between the two holds it too";
    ann_.reset();
    const auto after = session.join().use_count();
    EXPECT_LT(after, during);
    // The session itself holds it twice.
    EXPECT_EQ(after, 2);
}

}  // namespace
}  // namespace vw::nexus
