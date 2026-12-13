#include <VWClientCore/Menu/MenuBar.hpp>

#include <VWClientCore/Hud/HudBoard.hpp>
#include <VWClientCore/Hud/HudFollow.hpp>
#include <VWClientCore/Menu/SideButtons.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>
#include <string>
#include <string_view>

namespace vw::client {
namespace {

constexpr auto kDegree = HudSpots::kDegree;
constexpr float kFrame = 1.0F / 90.0F;

/// The whole way of a pinch: the bar hangs where the headset draws it and follows the head,
/// and whoever pinches looks at a place in their room.
class MenuBarTest : public testing::Test {
protected:
    MenuBarTest() {
        board_.lay_out(HudLayout::with_menu_bar(), HudFrame{});
        shown_ = SideButtons::with({"friends", "chat", "avatar", "inventory", "settings"},
                                   SideButtons::Form::Bar);
        auto importance = 100;
        for (const auto& button : shown_) {
            hang(SideButtons::kAll[button.number].name, importance);
            importance = std::min(importance, 81) - 1;
        }
        hang("microphone", 90);
        bar_ = MenuBar{shown_.size() - 1, 1};
        frame({});
    }

    void hang(std::string_view name, int importance) {
        board_.put({.name = std::string{name},
                    .half_width_metres = SideButtons::kRadiusMetres,
                    .half_height_metres = SideButtons::kRadiusMetres,
                    .is_in_row = true,
                    .half_row_metres = SideButtons::kHalfSlotMetres,
                    .importance = importance});
        names_.emplace_back(name);
    }

    /// From the eyes, `yaw` to the left and `pitch` upwards in the room.
    static wire::Vec3 way(float yaw, float pitch) {
        return {-std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)};
    }

    /// As PlayerHud and SideButtonsPass do.
    void draw() {
        places_.clear();
        follow_.update(head_, kFrame, bar_.is_open());
        const auto follow = follow_.way();
        for (std::size_t i = 0; i < names_.size(); ++i) {
            const auto is_page = i > 0 && i < shown_.size();
            const auto at = board_.place_of(names_[i]);
            if (!at || (is_page && !bar_.is_open())) {
                places_.emplace_back();
                continue;
            }
            // First the pitch and then the yaw of the bar turn what is in the view.
            const auto v = way(at->yaw, at->pitch);
            const auto y = v.y() * std::cos(follow.pitch) - v.z() * std::sin(follow.pitch);
            const auto z = v.y() * std::sin(follow.pitch) + v.z() * std::cos(follow.pitch);
            const auto x = v.x() * std::cos(follow.yaw) + z * std::sin(follow.yaw);
            const auto back = -v.x() * std::sin(follow.yaw) + z * std::cos(follow.yaw);
            const wire::Vec3 centre{head_.x + x * at->metres, head_.y + y * at->metres,
                                    head_.z + back * at->metres};
            const auto yaw = std::atan2(-x, -back);
            places_.push_back(RoundTarget{
                centre,
                {SideButtons::kRadiusMetres * std::cos(yaw), 0, -SideButtons::kRadiusMetres * std::sin(yaw)},
                {-y * std::sin(yaw) * -SideButtons::kRadiusMetres, std::hypot(x, back) * SideButtons::kRadiusMetres,
                 y * std::cos(yaw) * SideButtons::kRadiusMetres}});
        }
    }

    std::optional<std::size_t> frame(const HeldPinches& held) {
        head_.yaw += turning_ * kFrame;
        draw();
        pinches_.update(held);
        return bar_.update(pinches_, {.places = places_, .beside = nothing_, .head = head_}, kFrame);
    }

    /// A short pinch like one of a headset: the look counts as it begins.
    std::optional<std::size_t> pinch(const wire::Vec3& look, PinchUse use = PinchUse::Clicks) {
        const Pinch pinch{.number = ++count_, .ray = Ray{{head_.x, head_.y, head_.z}, look}, .use = use};
        const HeldPinches held = use == PinchUse::Moves ? HeldPinches{.walking = pinch, .other = {}}
                                                        : HeldPinches{.walking = {}, .other = pinch};
        std::optional<std::size_t> pressed;
        for (int i = 0; i < 12; ++i) {
            const auto now = frame(held);
            pressed = now ? now : pressed;
            if (i == 0) {
                was_free_ = pinches_.unclaimed().walking || pinches_.unclaimed().other;
            }
        }
        const auto now = frame({});
        // Draws what came of it, or nobody could look at that.
        static_cast<void>(frame({}));
        return now ? now : pressed;
    }
    std::optional<std::size_t> pinch_button(std::size_t number, PinchUse use = PinchUse::Clicks) {
        const auto& at = places_.at(number).value().centre;
        const auto length = std::hypot(at.x() - head_.x, at.y() - head_.y, at.z() - head_.z);
        return pinch({(at.x() - head_.x) / length, (at.y() - head_.y) / length, (at.z() - head_.z) / length}, use);
    }
    void wait(float seconds) {
        for (auto passed = 0.0F; passed < seconds; passed += kFrame) {
            static_cast<void>(frame({}));
        }
    }

    HudBoard board_;
    HudFollow follow_;
    std::vector<SideButtons::Shown> shown_;
    std::vector<std::string> names_;
    MenuBar bar_{0, 0};
    PinchClaims pinches_;
    std::vector<ButtonGroup::Place> places_;
    ButtonGroup::Place nothing_;
    HeadPose head_{.x = 0.4F, .y = 1.4F, .z = -0.2F};
    /// Radians in a second.
    float turning_ = 0.0F;
    std::uint32_t count_ = 0;
    bool was_free_ = false;
};

TEST_F(MenuBarTest, EveryButtonOpensItsPageAlsoWhileTheHeadTurns) {
    for (const auto turning : {0.0F, 25 * kDegree, -25 * kDegree}) {
        turning_ = turning;
        for (const auto use : {PinchUse::Clicks, PinchUse::Moves}) {
            for (std::size_t page = 1; page < shown_.size(); ++page) {
                EXPECT_FALSE(pinch_button(0, use));
                ASSERT_TRUE(bar_.is_open()) << "one pinch";
                EXPECT_EQ(pinch_button(page, use), page) << "and a second one for " << names_[page];
                EXPECT_FALSE(bar_.is_open());
            }
        }
    }
}

TEST_F(MenuBarTest, AllOtherPinchesWalkAndClickWithTheBarFoldedAndOpen) {
    constexpr float kNearAButton = 3.1F * kDegree;
    auto free = 0;
    for (const bool is_open : {false, true}) {
        for (auto yaw = -60; yaw <= 60; yaw += 5) {
            for (auto pitch = -50; pitch <= 45; pitch += 3) {
                const auto look = way(static_cast<float>(yaw) * kDegree, static_cast<float>(pitch) * kDegree);
                if (bar_.is_open() != is_open) {
                    static_cast<void>(pinch_button(0));
                }
                ASSERT_EQ(bar_.is_open(), is_open);
                const auto is_near = std::ranges::any_of(places_, [&](const ButtonGroup::Place& place) {
                    const auto metres = 1.75F;
                    return place && std::hypot(place->centre.x() - head_.x - look.x() * metres,
                                               place->centre.y() - head_.y - look.y() * metres,
                                               place->centre.z() - head_.z - look.z() * metres) <
                                        metres * kNearAButton;
                });
                if (is_near) {
                    continue;
                }
                for (const auto use : {PinchUse::Clicks, PinchUse::Moves}) {
                    EXPECT_FALSE(pinch(look, use));
                    EXPECT_TRUE(was_free_) << yaw << " " << pitch;
                    ++free;
                }
            }
        }
    }
    EXPECT_GT(free, 2400);
}

TEST_F(MenuBarTest, TheArrowAndAPinchBesideFoldIt) {
    static_cast<void>(pinch_button(0));
    static_cast<void>(pinch_button(0));
    EXPECT_FALSE(bar_.is_open());
    static_cast<void>(pinch_button(0));
    static_cast<void>(pinch(way(0, 0)));
    EXPECT_FALSE(bar_.is_open());
}

TEST_F(MenuBarTest, StaysOpenAfterASwitchUntilNobodyLooks) {
    static_cast<void>(pinch_button(0));
    EXPECT_EQ(pinch_button(1), 1U);
    EXPECT_FALSE(bar_.is_open());
    bar_.stay_open();
    wait(MenuBar::kOpenSeconds - 0.2F);
    EXPECT_TRUE(bar_.is_open());
    wait(0.4F);
    EXPECT_FALSE(bar_.is_open());
}

TEST_F(MenuBarTest, SlidesOutAndBack) {
    EXPECT_EQ(bar_.out(), 0.0F);
    static_cast<void>(pinch_button(0));
    EXPECT_LT(bar_.out(), 0.5F);
    wait(MenuBar::kSlideSeconds);
    EXPECT_EQ(bar_.out(), 1.0F);
    static_cast<void>(pinch_button(0));
    wait(MenuBar::kSlideSeconds);
    EXPECT_EQ(bar_.out(), 0.0F);
}

TEST_F(MenuBarTest, FoldsWhenNobodyLooksForAWhile) {
    static_cast<void>(pinch_button(0));
    wait(MenuBar::kOpenSeconds - 0.2F);
    EXPECT_TRUE(bar_.is_open());
    wait(0.4F);
    EXPECT_FALSE(bar_.is_open());
}

TEST_F(MenuBarTest, StaysWhileTheHeadPointsAtIt) {
    static_cast<void>(pinch_button(0));
    for (const auto below : {-20.0F, -37.0F}) {
        head_.pitch = below * kDegree;
        wait(3 * MenuBar::kOpenSeconds);
        EXPECT_TRUE(bar_.is_open()) << below << ", as deep as a player's head was who looked for a button";
    }
    head_.pitch = 0;
    wait(MenuBar::kOpenSeconds + 0.2F);
    EXPECT_FALSE(bar_.is_open());
}

TEST_F(MenuBarTest, TheMicrophoneWorksInBothAndFoldsNothing) {
    const auto microphone = names_.size() - 1;
    EXPECT_EQ(pinch_button(microphone), microphone);
    static_cast<void>(pinch_button(0));
    wait(3);
    EXPECT_EQ(pinch_button(microphone), microphone);
    wait(3);
    EXPECT_TRUE(bar_.is_open()) << "and counts as a look";
}

}  // namespace
}  // namespace vw::client
