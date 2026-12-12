#include <VWClientCore/Menu/WindowKeeper.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using Scene = WindowKeeper::Scene;

constexpr Scene kOutside{.has_window = true};
constexpr Scene kOutsideWithout{};
constexpr Scene kInWorld{.is_in_world = true};
constexpr Scene kInWorldWithWindow{.is_in_world = true, .has_window = true};
constexpr Scene kMenuWanted{.is_in_world = true, .is_menu_open = true};
constexpr Scene kMenu{.is_in_world = true, .is_menu_open = true, .has_window = true};

TEST(WindowKeeperTest, LeavesThingsAloneWhenTheyAreRight) {
    WindowKeeper keeper;
    for (const auto& scene : {kOutside, kInWorld, kMenu}) {
        for (double now = 0.0; now < 10.0; now += 0.25) {
            EXPECT_EQ(keeper.next(scene, now), WindowStep::None);
        }
    }
}

TEST(WindowKeeperTest, ClosesTheWindowAsSoonAsThePlayerIsInTheWorld) {
    WindowKeeper keeper;
    EXPECT_EQ(keeper.next(kOutside, 0.0), WindowStep::None);
    EXPECT_EQ(keeper.next(kInWorldWithWindow, 0.25), WindowStep::Close);
    EXPECT_EQ(keeper.next(kInWorldWithWindow, 0.5), WindowStep::None) << "it asked already";
    EXPECT_EQ(keeper.next(kInWorld, 0.75), WindowStep::None);
}

TEST(WindowKeeperTest, BringsTheWindowBackWhenTheWorldIsGone) {
    WindowKeeper keeper;
    EXPECT_EQ(keeper.next(kInWorld, 10.0), WindowStep::None);
    EXPECT_EQ(keeper.next(kOutsideWithout, 10.25), WindowStep::Open)
        << "the system stops an app that has neither";
    EXPECT_EQ(keeper.next(kOutside, 10.5), WindowStep::None);
}

TEST(WindowKeeperTest, AsksForNoSecondWindowWhenTheSystemOpensOne) {
    WindowKeeper keeper;
    EXPECT_EQ(keeper.next(kOutsideWithout, 0.0), WindowStep::None);
    EXPECT_EQ(keeper.next(kOutside, 0.25), WindowStep::None);
    EXPECT_EQ(keeper.next(kOutside, 5.0), WindowStep::None);
}

TEST(WindowKeeperTest, KeepsAskingWhileTheSystemDoesNotListen) {
    WindowKeeper keeper;
    int opened = 0;
    for (int i = 0; i <= 40; ++i) {
        opened += keeper.next(kOutsideWithout, i * 0.25) == WindowStep::Open ? 1 : 0;
    }
    EXPECT_EQ(opened, 5) << "after 0.5 s and then every 2 s";
    int closed = 0;
    for (int i = 0; i <= 40; ++i) {
        closed += keeper.next(kInWorldWithWindow, 20.0 + i * 0.25) == WindowStep::Close ? 1 : 0;
    }
    EXPECT_EQ(closed, 6);
}

TEST(WindowKeeperTest, OpensAndClosesTheMenuAtOnce) {
    WindowKeeper keeper;
    EXPECT_EQ(keeper.next(kInWorld, 0.0), WindowStep::None);
    EXPECT_EQ(keeper.next(kMenuWanted, 0.1), WindowStep::Open);
    EXPECT_EQ(keeper.next(kMenu, 0.2), WindowStep::None);
    EXPECT_EQ(keeper.next(kInWorldWithWindow, 0.3), WindowStep::Close);
}

TEST(WindowKeeperTest, KeepsTheMenusWindowForTheEntranceAfterLeaving) {
    WindowKeeper keeper;
    EXPECT_EQ(keeper.next(kMenu, 0.0), WindowStep::None);
    EXPECT_EQ(keeper.next(kOutside, 0.25), WindowStep::None);
    EXPECT_EQ(keeper.next(kOutside, 9.0), WindowStep::None);
}

TEST(WindowKeeperTest, FollowsTenVisitsInARow) {
    WindowKeeper keeper;
    bool has_window = true;
    double now = 0.0;
    for (int visit = 0; visit < 10; ++visit) {
        for (const bool is_in_world : {true, false}) {
            for (int i = 0; i < 8; ++i, now += 0.25) {
                const Scene scene{.is_in_world = is_in_world, .has_window = has_window};
                const auto step = keeper.next(scene, now);
                has_window = step == WindowStep::None ? has_window : step == WindowStep::Open;
            }
            EXPECT_EQ(has_window, !is_in_world) << "visit " << visit;
        }
    }
}

}  // namespace
}  // namespace vw::client
