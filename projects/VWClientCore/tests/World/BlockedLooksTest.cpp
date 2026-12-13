#include <VWClientCore/World/WorldVisit.hpp>

#include "Cities.hpp"

#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <optional>

namespace vw::client {
namespace {

constexpr PeerId kServer{1000};
constexpr PeerId kVisitor{1};
constexpr PlayerId kGrace{2};
const wire::WorldPosition kSpawn = kCities.place(0, 0, {512, 0, 512});

/// Grace wears a skin that she painted.
class BlockedLooksTest : public testing::Test {
protected:
    BlockedLooksTest() {
        auto look = std::make_shared<avatar::AvatarLook>();
        look->set_painted_skin(Sha256::Digest{7});
        look_ = std::move(look);
        server_.send(kVisitor, packets::VWWelcomePacket{PlayerId{1}, 30, kSpawn, PersonId{11}});
        server_.send(kVisitor, packets::VWPlayerJoinedPacket{kGrace, "Grace", PersonId{12}});
    }

    void say_look() { server_.send(kVisitor, packets::VWPlayerLookPacket{kGrace, look_}); }
    void say_blocked(bool is_blocked) {
        land::OwnFriends all;
        if (is_blocked) {
            all.blocked = {{PersonId{12}, "Grace"}};
        }
        server_.send(kVisitor, packets::VWFriendsPacket{all});
    }
    /// As it is drawn after the next step of the server. All pictures of others come from it.
    std::shared_ptr<const avatar::AvatarLook> drawn_look() {
        server_.send(kVisitor, packets::VWAvatarsPacket{++tick_, {{2, 0, kSpawn, {}, 0, 1}}});
        const auto snapshot = visit_.receive();
        EXPECT_TRUE(snapshot && snapshot->looks.size() == 1U);
        return snapshot && !snapshot->looks.empty() ? snapshot->looks.front() : nullptr;
    }
    bool is_painted() {
        const auto look = drawn_look();
        return look != nullptr && look->painted_skin() == look_->painted_skin();
    }

    net::LoopbackNetwork network_;
    net::LoopbackTransport server_ = network_.attach(kServer);
    net::LoopbackTransport client_ = network_.attach(kVisitor);
    std::uint32_t visits_ = 0;
    std::uint32_t tick_ = 5;
    std::shared_ptr<const avatar::AvatarLook> look_;
    WorldVisit<net::LoopbackTransport> visit_{client_, kServer, visits_, "Ada"};
};

TEST_F(BlockedLooksTest, BlockingTakesThePaintedSkinAwayAtOnceAndUnblockingBringsItBack) {
    say_look();
    EXPECT_TRUE(is_painted());
    say_blocked(true);
    EXPECT_EQ(drawn_look(), nullptr);
    say_blocked(false);
    EXPECT_TRUE(is_painted());
}

TEST_F(BlockedLooksTest, ASkinSavedWhileBlockedShowsOnlyAfterUnblocking) {
    say_blocked(true);
    say_look();
    EXPECT_EQ(drawn_look(), nullptr);
    say_blocked(false);
    EXPECT_TRUE(is_painted());
}

}  // namespace
}  // namespace vw::client
