#include <VWClientCore/Import/PreviewDesk.hpp>

#include <VWClientCore/Movement/IGround.hpp>

#include "../World/Cities.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

class Slope : public IGround<Slope> {
public:
    bool is_known = true;

private:
    friend IGround<Slope>;
    [[nodiscard]] GroundPoint do_at(float x, float /*z*/) const { return {.height = 10 + x / 2, .is_known = is_known}; }
    [[nodiscard]] float do_sea_level() const { return 0.0F; }
};

class PreviewDeskTest : public ::testing::Test {
protected:
    PreviewDeskTest() { scene_.room.set_height(10.0F); }

    /// 1 m wide, high and deep.
    void bring() {
        link_.models.publish(PreviewModel{.number = 7, .facts = {.high = {1, 1, 1}}});
        step();
    }
    void step() { desk_.update(claims_, scene_, ground_); }
    void pinch(std::uint32_t number, float x, float y, float z, Ray look, PinchUse use = PinchUse::Clicks) {
        HeldPinches held;
        held.other = Pinch{.number = number, .x = x, .y = y, .z = z, .ray = look, .use = use};
        claims_.update(held);
        step();
    }
    void open_hand() {
        claims_.update({});
        step();
    }
    [[nodiscard]] wire::Vec3 place() const { return scene_.scene.from(desk_.moment()->pose.place); }
    [[nodiscard]] Ray at_it() const {
        const auto there = place();
        const auto y = there.y() + 0.5F - 11.6F;
        const auto length = std::hypot(there.x(), y, there.z());
        return {{0, 1.6F, 0}, {there.x() / length, y / length, there.z() / length}};
    }

    Slope ground_;
    PreviewLink link_;
    PinchClaims claims_;
    PreviewScene scene_{.room = {}, .head = {.y = 1.6F}, .scene = Scene{kCities.place(3, 4, {100, 0, 100})}};
    PreviewDesk desk_{link_};
};

TEST_F(PreviewDeskTest, StandsOnTheGroundInFrontOfThePlayer) {
    EXPECT_FALSE(desk_.moment());
    bring();
    ASSERT_TRUE(desk_.moment());
    EXPECT_NEAR(place().x(), 0.0F, 1e-3F);
    EXPECT_NEAR(place().y(), 10.0F, 1e-3F);
    EXPECT_LT(place().z(), -1.5F);
    ASSERT_NE(desk_.moment()->mark, nullptr);
    EXPECT_FALSE(desk_.moment()->mark->empty());
    const auto* report = link_.reports.take();
    ASSERT_NE(report, nullptr);
    EXPECT_EQ(report->number, 7U);
    EXPECT_EQ(length(offset_between(report->spot->place, desk_.moment()->pose.place)), 0.0F);
}

TEST_F(PreviewDeskTest, WaitsForTheLand) {
    ground_.is_known = false;
    bring();
    EXPECT_FALSE(desk_.moment());
    ground_.is_known = true;
    step();
    EXPECT_TRUE(desk_.moment());
}

TEST_F(PreviewDeskTest, FollowsTheHandThatClicksAndStaysOnTheGround) {
    bring();
    const auto look = at_it();
    pinch(1, 0.3F, 1.0F, -0.3F, look);
    EXPECT_TRUE(claims_.claimed().other);
    pinch(1, 0.5F, 1.4F, -0.3F, look);
    EXPECT_GT(place().x(), 0.2F) << "further than the hand, as it is out of reach";
    EXPECT_NEAR(place().y(), 10 + place().x() / 2, 1e-3F);
    const auto before = place();
    open_hand();
    pinch(2, 0.5F, 1.4F, -0.3F, {{0, 1.6F, 0}, {1, 0, 0}});
    pinch(2, 0.9F, 1.4F, -0.3F, {{0, 1.6F, 0}, {1, 0, 0}});
    EXPECT_EQ(place().x(), before.x()) << "that pinch was somewhere else";
    EXPECT_TRUE(claims_.unclaimed().other);
}

TEST_F(PreviewDeskTest, TheHandThatWalksNeverTakesIt) {
    bring();
    pinch(1, 0.3F, 1.0F, -0.3F, at_it(), PinchUse::Moves);
    EXPECT_TRUE(claims_.unclaimed().other);
}

TEST_F(PreviewDeskTest, AFingerOnGlassKeepsItUnderItself) {
    scene_.is_on_glass = true;
    bring();
    // 0.5 m ahead of the eyes, on the line to the foot of the thing.
    const auto away = -place().z();
    const auto on_glass = [&](float x, float z) {
        return std::array{x / z * 0.5F, 1.6F - 1.6F / z * 0.5F, -0.5F};
    };
    const auto first = on_glass(0.0F, away);
    const auto then = on_glass(0.0F, away + 3.0F);
    const auto look = at_it();
    pinch(1, first[0], first[1], first[2], look);
    pinch(1, then[0], then[1], then[2], look);
    EXPECT_NEAR(place().z(), -(away + 3.0F), 0.01F);
}

TEST_F(PreviewDeskTest, TurnsAndGrowsInTheHand) {
    bring();
    ASSERT_TRUE(link_.steps.post(PreviewLink::DragFor{PreviewDrag::Size}));
    step();
    const auto look = at_it();
    pinch(1, 0.3F, 1.0F, -0.3F, look);
    pinch(1, 0.3F, 1.0F + PreviewGrip::kMetresForDouble, -0.3F, look);
    EXPECT_NEAR(desk_.moment()->pose.scale, 2.0F, 1e-4F);
    open_hand();
    ASSERT_TRUE(link_.steps.post(PreviewLink::DragFor{PreviewDrag::Turn}));
    step();
    const auto yaw = desk_.moment()->pose.yaw;
    pinch(2, 0.0F, 1.0F, -0.3F, look);
    pinch(2, PreviewGrip::kMetresForATurn / 4, 1.0F, -0.3F, look);
    EXPECT_NEAR(desk_.moment()->pose.yaw - yaw, std::numbers::pi_v<float> / 2, 1e-4F);
}

TEST_F(PreviewDeskTest, DoesWhatThePageAsksAndGoesAway) {
    bring();
    static_cast<void>(link_.reports.take());
    ASSERT_TRUE(link_.steps.post(PreviewLink::ScaleTo{0.01F}));
    ASSERT_TRUE(link_.steps.post(PreviewLink::StandUp{}));
    step();
    const auto* report = link_.reports.take();
    ASSERT_NE(report, nullptr);
    EXPECT_FLOAT_EQ(report->scale, 0.01F);
    EXPECT_TRUE(report->is_tipped);
    link_.models.publish(std::nullopt);
    step();
    EXPECT_FALSE(desk_.moment());
    ASSERT_NE(report = link_.reports.take(), nullptr);
    EXPECT_EQ(report->number, 0U);
}

}  // namespace
}  // namespace vw::client
