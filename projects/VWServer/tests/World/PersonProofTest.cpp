#include <VWServer/World/WorldServer.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <deque>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace vw::server {
namespace {

/// Vouches for one person, and counts how often it is asked.
class VouchingTransport : public net::ITransport<VouchingTransport> {
public:
    explicit VouchingTransport(const PersonKey& trusted) : trusted_(trusted) {}

    template <typename Packet>
    void arrives(PeerId from, const Packet& packet) {
        frames_.emplace_back(from, Packet::kChannel, packet.to_frame());
    }

    std::size_t checks = 0;
    std::set<PeerId> dropped;
    std::multiset<packets::PacketId> sent;

private:
    friend class net::ITransport<VouchingTransport>;

    bool do_send(PeerId, packets::Channel, const ByteBuffer& frame) {
        sent.insert(static_cast<packets::PacketId>(frame.front()));
        return true;
    }
    template <typename Handler>
    std::size_t do_poll(Handler& handler) {
        const auto frames = std::exchange(frames_, {});
        for (const auto& [from, channel, frame] : frames) {
            if (!dropped.contains(from)) {
                handler(from, channel, ByteView{frame});
            }
        }
        return frames.size();
    }
    static std::vector<PeerId> do_take_arrived() { return {}; }
    static std::vector<PeerId> do_take_departed() { return {}; }
    static std::size_t do_unsent_bytes(PeerId) { return 0; }
    void do_drop(PeerId peer) { dropped.insert(peer); }
    static std::string do_origin_of(PeerId) { return "device"; }
    static bool do_keeps_private(PeerId) { return true; }
    static std::optional<DeviceKey> do_device_of(PeerId) { return DeviceKey{}; }
    static std::optional<PersonProof> do_own_proof() { return std::nullopt; }
    bool do_vouches_for(PeerId, const PersonProof& proof) {
        ++checks;
        return proof.person == trusted_;
    }

    PersonKey trusted_;
    std::deque<std::tuple<PeerId, packets::Channel, ByteBuffer>> frames_;
};

class PersonProofTest : public testing::Test {
protected:
    static constexpr PeerId kPeer{1};

    void step() { world_.step(now_); }

    PersonKey person_{{1, 2, 3}};
    packets::VWPersonProofPacket good_{PersonProof{person_, {}}};
    packets::VWPersonProofPacket wrong_{PersonProof{PersonKey{{6, 6, 6}}, {}}};
    packets::VWHelloPacket hello_{kProtocolVersion, "someone"};
    VouchingTransport transport_{person_};
    WorldServer<VouchingTransport> world_{transport_, WorldRules{}};
    TimePoint now_{std::chrono::hours{1}};
};

TEST_F(PersonProofTest, SomeoneWhoProvesWhoTheyAreGetsIn) {
    transport_.arrives(kPeer, good_);
    transport_.arrives(kPeer, hello_);
    step();
    EXPECT_EQ(transport_.checks, 1U);
    EXPECT_EQ(world_.player_count(), 1U);
    EXPECT_TRUE(transport_.sent.contains(packets::PacketId::Welcome));
}

TEST_F(PersonProofTest, SomeoneWithoutAProofIsAGuest) {
    transport_.arrives(kPeer, hello_);
    step();
    EXPECT_EQ(transport_.checks, 0U);
    EXPECT_EQ(world_.player_count(), 1U);
}

TEST_F(PersonProofTest, AWrongProofEndsTheVisit) {
    transport_.arrives(kPeer, wrong_);
    transport_.arrives(kPeer, hello_);
    step();
    EXPECT_TRUE(transport_.dropped.contains(kPeer));
    EXPECT_EQ(world_.player_count(), 0U);
}

TEST_F(PersonProofTest, ManyProofsOnOneConnectionCostOneCheck) {
    for (int i = 0; i < 1000; ++i) {
        transport_.arrives(kPeer, good_);
        transport_.arrives(PeerId{2}, wrong_);
    }
    step();
    EXPECT_EQ(transport_.checks, 2U);
    EXPECT_EQ(transport_.dropped, (std::set{kPeer, PeerId{2}}));
}

TEST_F(PersonProofTest, NobodyChangesWhoTheyAreInTheWorld) {
    transport_.arrives(kPeer, hello_);
    transport_.arrives(kPeer, good_);
    step();
    EXPECT_EQ(transport_.checks, 0U);
    EXPECT_TRUE(transport_.dropped.contains(kPeer));
}

}  // namespace
}  // namespace vw::server
