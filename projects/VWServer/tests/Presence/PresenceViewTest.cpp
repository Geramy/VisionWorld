#include "../World/Cities.hpp"

#include <VWServer/Presence/PresenceNews.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <vector>

namespace vw::server {
namespace {

constexpr float kView = 256.0F;

class PresenceViewTest : public testing::Test {
protected:
    static wire::WorldPosition at(float metres) {
        return moved_by(kCities.place(0, 0, {}), {metres, 0, 0});
    }

    const PlayerSession& add(std::uint64_t peer, float metres) {
        return sessions_.join(PeerId{peer}, "Someone", at(metres), {});
    }

    void move_to(PeerId peer, float metres) {
        sessions_.find(peer)->accept({1, 0, at(metres), {}, 0}, {});
    }

    std::vector<PresenceView::Change> update(std::size_t limit = 100) {
        std::vector<const PlayerSession*> all;
        std::vector<const PlayerSession*> by_slot(sessions_.size() + 1, nullptr);
        for (const auto& [peer, session] : sessions_) {
            all.push_back(&session);
            by_slot.resize(std::max(by_slot.size(), session.slot() + 1), nullptr);
            by_slot[session.slot()] = &session;
        }
        return view_.update(*sessions_.find(kViewer), all, by_slot, limit);
    }

    static constexpr PeerId kViewer{1};
    SessionTable sessions_;
    PresenceView view_{kView};
};

TEST_F(PresenceViewTest, TellsOnceAboutThoseNearAndNeverAboutThoseFar) {
    add(1, 0);
    const auto near = add(2, 100).player();
    add(3, 300);
    const auto changes = update();
    ASSERT_EQ(changes.size(), 1U);
    EXPECT_EQ(changes[0].player, near);
    EXPECT_NE(changes[0].arrived, nullptr);
    EXPECT_TRUE(update().empty());
}

TEST_F(PresenceViewTest, WhoeverComesAndGoesBetweenTurnsIsNotNews) {
    add(1, 0);
    EXPECT_TRUE(update().empty());
    for (std::uint64_t i = 0; i < 1000; ++i) {
        add(2 + i, 1);
        sessions_.leave(PeerId{2 + i});
    }
    EXPECT_TRUE(update().empty());
}

TEST_F(PresenceViewTest, AnotherPlayerInTheSamePlaceIsNews) {
    add(1, 0);
    const auto first = add(2, 1).player();
    ASSERT_EQ(update().size(), 1U);
    sessions_.leave(PeerId{2});
    const auto second = add(3, 1).player();
    const auto changes = update();
    ASSERT_EQ(changes.size(), 2U);
    EXPECT_EQ(changes[0].player, first);
    EXPECT_EQ(changes[0].arrived, nullptr);
    EXPECT_EQ(changes[1].player, second);
    EXPECT_NE(changes[1].arrived, nullptr);
}

TEST_F(PresenceViewTest, WalkingAlongTheEdgeIsNotNews) {
    add(1, 0);
    add(2, kView - 1);
    EXPECT_EQ(update().size(), 1U);
    for (int i = 0; i < 10; ++i) {
        move_to(PeerId{2}, kView + 20);
        EXPECT_TRUE(update().empty());
        move_to(PeerId{2}, kView - 20);
        EXPECT_TRUE(update().empty());
    }
    move_to(PeerId{2}, 2 * kView);
    ASSERT_EQ(update().size(), 1U);
    move_to(PeerId{2}, 0);
    EXPECT_EQ(update().size(), 1U) << "coming back is news again";
}

TEST_F(PresenceViewTest, ANewLookIsNewsOnceForThoseWhoKnowThePlayer) {
    add(1, 0);
    add(2, 1);
    sessions_.find(PeerId{2})->set_look(std::make_shared<const avatar::AvatarLook>(), 1);
    ASSERT_EQ(update().size(), 1U);
    EXPECT_TRUE(update().empty()) << "it came with the player";
    sessions_.find(PeerId{2})->set_look(nullptr, 2);
    const auto changes = update(0);
    ASSERT_EQ(changes.size(), 1U);
    EXPECT_TRUE(changes[0].was_known);
    EXPECT_TRUE(update().empty());
    add(3, 2);
    sessions_.find(PeerId{3})->set_look(nullptr, 3);
    EXPECT_FALSE(update().at(0).was_known);
}

TEST_F(PresenceViewTest, AnnouncesAFewAtATimeAndTheLongestHereFirst) {
    add(1, 0);
    for (std::uint64_t i = 0; i < 10; ++i) {
        add(100 - i, 1);
    }
    std::vector<PlayerId> told;
    for (auto changes = update(4); !changes.empty(); changes = update(4)) {
        EXPECT_LE(changes.size(), 4U);
        for (const auto& change : changes) {
            told.push_back(change.player);
        }
    }
    EXPECT_EQ(told.size(), 10U);
    EXPECT_TRUE(std::ranges::is_sorted(told));
}

}  // namespace
}  // namespace vw::server
