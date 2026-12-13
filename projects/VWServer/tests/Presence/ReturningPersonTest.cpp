#include <VWServer/World/WorldServer.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <deque>
#include <map>
#include <set>
#include <string>
#include <tuple>

namespace vw::server {
namespace {

/// Believes everyone, and knows the device that each connection is from.
class HonestTransport : public net::ITransport<HonestTransport> {
public:
    template <typename Packet>
    void arrives(PeerId from, const Packet& packet) {
        frames_.emplace_back(from, Packet::kChannel, packet.to_frame());
    }

    std::map<PeerId, std::string> devices;
    std::map<PeerId, wire::WorldPosition> starts;
    std::set<PeerId> dropped;
    std::set<PeerId> told_of_other_device;

private:
    friend class net::ITransport<HonestTransport>;

    bool do_send(PeerId to, packets::Channel channel, const ByteBuffer& frame) {
        packets::PacketDispatcher<packets::VWWelcomePacket, packets::VWOtherDevicePacket>::dispatch(
            channel, ByteView{frame}, [&](const auto& packet) {
                if constexpr (requires { packet.spawn(); }) {
                    starts.insert_or_assign(to, packet.spawn());
                } else {
                    told_of_other_device.insert(to);
                }
            });
        return true;
    }
    template <typename Handler>
    std::size_t do_poll(Handler& handler) {
        const auto frames = std::exchange(frames_, {});
        for (const auto& [from, channel, frame] : frames) {
            handler(from, channel, ByteView{frame});
        }
        return frames.size();
    }
    static std::vector<PeerId> do_take_arrived() { return {}; }
    static std::vector<PeerId> do_take_departed() { return {}; }
    static std::size_t do_unsent_bytes(PeerId) { return 0; }
    void do_drop(PeerId peer) { dropped.insert(peer); }
    std::string do_origin_of(PeerId peer) { return devices[peer]; }
    static std::optional<DeviceKey> do_device_of(PeerId) { return DeviceKey{}; }
    static std::optional<PersonProof> do_own_proof() { return std::nullopt; }
    static bool do_keeps_private(PeerId) { return true; }
    static bool do_vouches_for(PeerId, const PersonProof&) { return true; }

    std::deque<std::tuple<PeerId, packets::Channel, ByteBuffer>> frames_;
};

class ReturningPersonTest : public testing::Test {
protected:
    static constexpr std::uint32_t kStepsOfAFarewell = 70;

    static WorldRules rules() {
        WorldRules rules;
        rules.checks_height = false;
        return rules;
    }

    void step(std::uint32_t times = 1) {
        for (; times > 0; --times) {
            now_ += std::chrono::milliseconds{33};
            world_.step(now_);
        }
    }

    /// Returns where they start.
    wire::WorldPosition enter(PeerId peer, std::uint8_t person, const std::string& device) {
        transport_.devices[peer] = device;
        if (person != 0) {
            transport_.arrives(peer, packets::VWPersonProofPacket{PersonProof{{{person}}, {}}});
        }
        transport_.arrives(peer, packets::VWHelloPacket{kProtocolVersion, "someone"});
        step();
        return transport_.starts.at(peer);
    }

    /// Walks 20 m to the side.
    void walk(PeerId peer) {
        auto place = transport_.starts.at(peer);
        for (std::uint32_t i = 1; i <= 20; ++i) {
            step(2);
            place = moved_by(place, {1.0F, 0.0F, 0.0F});
            transport_.arrives(peer, packets::VWMovePacket{
                                         wire::Move{i, i * 66, place, wire::Vec3{}, 1.5F}});
        }
        step();
    }

    static float metres(const wire::WorldPosition& from, const wire::WorldPosition& to) {
        const auto way = offset_between(from, to);
        return std::hypot(way.x(), way.z());
    }

    HonestTransport transport_;
    WorldServer<HonestTransport> world_{transport_, rules()};
    TimePoint now_{std::chrono::hours{1}};
};

TEST_F(ReturningPersonTest, GoesOnWhereTheyWere) {
    const auto start = enter(PeerId{1}, 7, "headset");
    walk(PeerId{1});
    transport_.arrives(PeerId{1}, packets::VWLeavePacket{});
    step(30 * 60);
    const auto back = enter(PeerId{2}, 7, "headset");
    EXPECT_GT(metres(start, back), 17.0F);
    EXPECT_EQ(world_.player_count(), 1U);
}

TEST_F(ReturningPersonTest, GoesOnAlsoWhenTheServerHasNotNoticedThatTheyLeft) {
    const auto start = enter(PeerId{1}, 7, "headset");
    walk(PeerId{1});
    const auto back = enter(PeerId{2}, 7, "headset");
    EXPECT_GT(metres(start, back), 17.0F);
    EXPECT_EQ(world_.player_count(), 1U);
    step(kStepsOfAFarewell);
    EXPECT_TRUE(transport_.dropped.contains(PeerId{1}));
}

TEST_F(ReturningPersonTest, GoesOnWithAnotherDeviceWhereTheyWere) {
    const auto start = enter(PeerId{1}, 7, "headset");
    walk(PeerId{1});
    EXPECT_GT(metres(start, enter(PeerId{2}, 7, "phone")), 17.0F);
    EXPECT_EQ(world_.player_count(), 1U);
    EXPECT_EQ(transport_.told_of_other_device, std::set{PeerId{1}});
    EXPECT_FALSE(transport_.dropped.contains(PeerId{1})) << "it has yet to hear why";

    transport_.arrives(PeerId{1}, packets::VWHelloPacket{kProtocolVersion, "someone"});
    step();
    EXPECT_EQ(world_.player_count(), 1U) << "nobody comes back on a connection that ends";
    step(kStepsOfAFarewell);
    EXPECT_TRUE(transport_.dropped.contains(PeerId{1}));
    EXPECT_FALSE(transport_.dropped.contains(PeerId{2}));
}

TEST_F(ReturningPersonTest, TheHeadsetThatWakesGoesOnWhereThePhoneIs) {
    const auto start = enter(PeerId{1}, 7, "headset");
    transport_.arrives(PeerId{1}, packets::VWLeavePacket{});
    step();
    static_cast<void>(enter(PeerId{2}, 7, "phone"));
    EXPECT_TRUE(transport_.told_of_other_device.empty());
    walk(PeerId{2});
    EXPECT_GT(metres(start, enter(PeerId{3}, 7, "headset")), 17.0F);
    EXPECT_EQ(world_.player_count(), 1U);
    EXPECT_EQ(transport_.told_of_other_device, std::set{PeerId{2}});
}

TEST_F(ReturningPersonTest, TwoGuestsAreNotTheSamePerson) {
    static_cast<void>(enter(PeerId{1}, 0, "headset"));
    static_cast<void>(enter(PeerId{2}, 0, "phone"));
    EXPECT_EQ(world_.player_count(), 2U);
    EXPECT_TRUE(transport_.told_of_other_device.empty());
}

TEST_F(ReturningPersonTest, NobodyElseGetsTheirPlace) {
    const auto start = enter(PeerId{1}, 7, "headset");
    walk(PeerId{1});
    transport_.arrives(PeerId{1}, packets::VWLeavePacket{});
    EXPECT_LT(metres(start, enter(PeerId{2}, 8, "headset")), 10.0F);
    EXPECT_LT(metres(start, enter(PeerId{3}, 0, "headset")), 10.0F);
}

TEST_F(ReturningPersonTest, StartsAnewAfterALongTime) {
    const auto start = enter(PeerId{1}, 7, "headset");
    walk(PeerId{1});
    transport_.arrives(PeerId{1}, packets::VWLeavePacket{});
    step(30 * 60 * KeptPlaces::kMinutes + 60);
    EXPECT_LT(metres(start, enter(PeerId{2}, 7, "headset")), 10.0F);
}

TEST(KeptPlacesTest, HoldsNoMoreThanWhoLeftInTheLastMinutes) {
    constexpr std::uint16_t kRate = 30;
    constexpr std::uint32_t kPeople = 60;
    KeptPlaces places{kRate};
    const PlayerSession session{PlayerId{1}, PeerId{1}, "a", wire::WorldPosition{}, TimePoint{}};
    for (std::uint32_t minute = 0; minute < kPeople; ++minute) {
        PersonKey person;
        person.bytes[0] = static_cast<std::uint8_t>(minute);
        places.keep(person, &session, minute * 60 * kRate);
    }
    EXPECT_LE(places.size(), KeptPlaces::kMinutes + 2U);
    places.keep(std::nullopt, &session, 0);
    EXPECT_FALSE(places.take(std::nullopt, 0));
}

}  // namespace
}  // namespace vw::server
