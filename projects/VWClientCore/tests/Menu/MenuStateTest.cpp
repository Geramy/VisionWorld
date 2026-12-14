#include <VWClientCore/Menu/MenuState.hpp>
#include <VWClientCore/Menu/ControllerFrame.hpp>
#include <VWClientCore/Threads/Mailbox.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using Trail = std::vector<std::string>;

MenuState in_world() {
    MenuState menu{{"people", "settings", "moving"}};
    menu.enter_world();
    return menu;
}

TEST(MenuStateTest, AMenuOpenedAndAcceptedInOneFrameKeepsTheSticksFromWalking) {
    enum class Press { Toolbar, Target, Accept };
    for (const auto opens : {Press::Toolbar, Press::Target}) {
        Mailbox<Press> inbox;
        ASSERT_TRUE(inbox.post(opens));
        ASSERT_TRUE(inbox.post(Press::Accept));
        bool owns = false;
        auto takes_frame = [&] {
            return controller_took_frame(inbox, [&] { return owns; }, [&](Press command) {
                owns = command != Press::Accept;
                return false;
            });
        };
        EXPECT_TRUE(takes_frame());
        EXPECT_FALSE(owns);
        EXPECT_FALSE(takes_frame());
    }
}

TEST(MenuStateTest, ATargetCommandKeepsTheFrameEvenWhenTheAimMisses) {
    Mailbox<bool> inbox;
    ASSERT_TRUE(inbox.post(true));
    ASSERT_TRUE(inbox.post(false));
    EXPECT_TRUE(controller_took_frame(inbox, [] { return false; }, [](bool targets) { return targets; }));
    EXPECT_FALSE(controller_took_frame(inbox, [] { return false; }, [](bool targets) { return targets; }));
}

TEST(MenuStateTest, OpensAndClosesWithTheSameAction) {
    auto menu = in_world();
    EXPECT_FALSE(menu.is_open());
    menu.toggle();
    EXPECT_TRUE(menu.is_open());
    menu.toggle();
    EXPECT_FALSE(menu.is_open());
}

TEST(MenuStateTest, AButtonOpensItsPageAndClosesItAgain) {
    auto menu = in_world();
    menu.press("people");
    EXPECT_TRUE(menu.is_open());
    EXPECT_EQ(menu.trail(), Trail{"people"});
    menu.press("settings");
    EXPECT_EQ(menu.trail(), Trail{"settings"}) << "another button goes to its own page";
    menu.press("settings");
    EXPECT_FALSE(menu.is_open());
    menu.press("");
    EXPECT_TRUE(menu.is_open());
    EXPECT_TRUE(menu.trail().empty());
    menu.press("");
    EXPECT_FALSE(menu.is_open());
}

TEST(MenuStateTest, AButtonAlsoClosesWhatThePlayerWentToThemselves) {
    auto menu = in_world();
    menu.press("");
    menu.show({"people"});
    menu.press("people");
    EXPECT_FALSE(menu.is_open());

    menu.press("settings");
    menu.show({"settings", "moving"});
    menu.press("settings");
    EXPECT_FALSE(menu.is_open()) << "also from further in";

    menu.press("people");
    menu.show({});
    menu.press("");
    EXPECT_FALSE(menu.is_open()) << "the first page was there already";
}

TEST(MenuStateTest, OpeningAPageTwiceLeavesItOpen) {
    auto menu = in_world();
    menu.open("people");
    menu.open("people");
    EXPECT_TRUE(menu.is_open());
    EXPECT_EQ(menu.trail(), Trail{"people"});
}

TEST(MenuStateTest, APageThatDoesNotExistDoesNotOpen) {
    auto menu = in_world();
    menu.press("shop");
    EXPECT_FALSE(menu.is_open());
    menu.leave_world();
    menu.press("people");
    EXPECT_FALSE(menu.is_open()) << "only in the world";
}

TEST(MenuStateTest, DoesNotOpenOutsideTheWorld) {
    MenuState menu{{"settings"}};
    menu.toggle();
    EXPECT_FALSE(menu.is_open());
}

TEST(MenuStateTest, ShowsPagesOutsideTheWorldToo) {
    MenuState menu{{"settings"}};
    menu.show({"settings"});
    EXPECT_EQ(menu.trail(), Trail{"settings"});
}

TEST(MenuStateTest, GoesIntoPagesAndBack) {
    auto menu = in_world();
    menu.toggle();
    menu.show({"settings"});
    menu.show({"settings", "moving"});
    EXPECT_EQ(menu.trail(), (Trail{"settings", "moving"}));
    menu.show({"settings"});
    menu.show({});
    EXPECT_TRUE(menu.trail().empty());
    EXPECT_TRUE(menu.is_open()) << "back on the first page it stays open";
}

TEST(MenuStateTest, NeverGoesRoundInCircles) {
    auto menu = in_world();
    menu.show({"settings", "moving", "settings"});
    EXPECT_EQ(menu.trail(), Trail{"settings"});
}

TEST(MenuStateTest, LeavesOutPagesThatDoNotExist) {
    auto menu = in_world();
    menu.show({"shop", "people"});
    EXPECT_EQ(menu.trail(), Trail{"people"});
}

TEST(MenuStateTest, OpensAtTheFirstPageEachTime) {
    auto menu = in_world();
    menu.toggle();
    menu.show({"settings"});
    menu.close();
    menu.toggle();
    EXPECT_TRUE(menu.trail().empty());
}

TEST(MenuStateTest, ClosesWithTheWorld) {
    auto menu = in_world();
    menu.toggle();
    menu.show({"people"});
    menu.leave_world();
    EXPECT_FALSE(menu.is_open());
    EXPECT_TRUE(menu.trail().empty());
    menu.enter_world();
    EXPECT_FALSE(menu.is_open());
}

TEST(MenuStateTest, KeepsItsPageWhileTheWorldIsOnlyMentionedAgain) {
    auto menu = in_world();
    menu.toggle();
    menu.show({"settings"});
    menu.enter_world();
    EXPECT_TRUE(menu.is_open());
    EXPECT_EQ(menu.trail(), Trail{"settings"});
}

TEST(MenuStateTest, KeepsAnEntrancePageUntilThePlayerEnters) {
    MenuState menu{{"settings"}};
    menu.show({"settings"});
    menu.leave_world();
    EXPECT_EQ(menu.trail(), Trail{"settings"});
    menu.enter_world();
    EXPECT_TRUE(menu.trail().empty());
}

}  // namespace
}  // namespace vw::client
