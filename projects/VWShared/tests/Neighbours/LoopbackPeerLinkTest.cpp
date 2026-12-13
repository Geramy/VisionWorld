#include <VWShared/Neighbours/LoopbackPeerLink.hpp>
#include <VWShared/Packets/Voice/VWVoicePacket.hpp>

#include <gtest/gtest.h>

#include <vector>

namespace vw::net {
namespace {

constexpr PlayerId kAnn{1};
constexpr PlayerId kBob{2};

class LoopbackPeerLinkTest : public testing::Test {
protected:
    static void link(LoopbackPeerLink& one, std::vector<PlayerId> players) {
        std::vector<Neighbour> neighbours;
        for (const auto player : players) {
            neighbours.push_back({.player = player, .endpoint = {}, .local_endpoints = {}});
        }
        one.link_with(neighbours);
    }
    static std::vector<PlayerId> heard_by(LoopbackPeerLink& one) {
        std::vector<PlayerId> speakers;
        one.poll([&](PlayerId from, ByteView) { speakers.push_back(from); });
        return speakers;
    }

    std::shared_ptr<PeerStreet> street_ = std::make_shared<PeerStreet>();
    LoopbackPeerLink ann_{kAnn, street_};
    LoopbackPeerLink bob_{kBob, street_};
    packets::VWVoicePacket word_{wire::VoiceFrame{0, 1, 1}, ByteBuffer(10)};
};

TEST_F(LoopbackPeerLinkTest, WorksOnceBothKnowOfEachOther) {
    EXPECT_FALSE(ann_.send(kBob, word_));
    link(ann_, {kBob});
    EXPECT_TRUE(ann_.send(kBob, word_));
    EXPECT_TRUE(heard_by(bob_).empty());

    link(bob_, {kAnn});
    ann_.send(kBob, word_);
    EXPECT_EQ(heard_by(bob_), std::vector{kAnn});
}

TEST_F(LoopbackPeerLinkTest, CutsOffAtOnce) {
    link(ann_, {kBob});
    link(bob_, {kAnn});
    ann_.send(kBob, word_);
    link(bob_, {});
    EXPECT_TRUE(heard_by(bob_).empty()) << "what was under way counts as well";
    EXPECT_FALSE(bob_.send(kAnn, word_));
}

TEST_F(LoopbackPeerLinkTest, TakesNoMoreThanTheLimit) {
    std::vector<PlayerId> crowd;
    for (std::uint64_t i = 10; i < 30; ++i) {
        crowd.push_back(PlayerId{i});
    }
    link(ann_, crowd);
    EXPECT_TRUE(ann_.send(crowd[Neighbour::kMost - 1], word_));
    EXPECT_FALSE(ann_.send(crowd[Neighbour::kMost], word_));
}

}  // namespace
}  // namespace vw::net
