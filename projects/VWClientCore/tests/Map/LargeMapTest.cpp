#include <VWClientCore/Map/LargeMap.hpp>

#include "../World/Cities.hpp"

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

constexpr HeadPose kHead{.x = 0.2F, .y = 1.6F, .z = -0.1F, .yaw = 0.7F, .pitch = -0.2F};
const wire::WorldPosition kHere = kCities.place(0, -1, {500, 0, 500});

class LargeMapTest : public testing::Test {
protected:
    static constexpr float kFrame = 1.0F / 90.0F;

    void frame() {
        pinches_.update(held_);
        map_.update(pinches_, kFrame);
    }
    void run(float seconds) {
        for (auto passed = 0.0F; passed < seconds; passed += kFrame) {
            frame();
        }
    }

    /// As if the player looked at a spot of a map, in its radii.
    static Ray look_at(const RoundTarget& target, const MapPoint& spot) {
        const auto towards = [&](float centre, float right, float up, float eye) {
            return centre + right * spot.right + up * spot.up - eye;
        };
        const auto x = towards(target.centre.x(), target.right.x(), target.up.x(), kHead.x);
        const auto y = towards(target.centre.y(), target.right.y(), target.up.y(), kHead.y);
        const auto z = towards(target.centre.z(), target.right.z(), target.up.z(), kHead.z);
        const auto length = std::hypot(x, y, z);
        return {{kHead.x, kHead.y, kHead.z}, {x / length, y / length, z / length}};
    }

    Pinch pinch(const Ray& ray) { return {.number = ++count_, .x = 0, .y = 1, .z = 0, .ray = ray}; }

    void release() {
        held_ = {};
        frame();
    }

    void open() {
        map_.open(kHead, kHere);
        ASSERT_TRUE(map_.is_open());
    }

    HeldPinches held_;
    std::uint32_t count_ = 0;
    PinchClaims pinches_;
    LargeMap map_;
};

TEST_F(LargeMapTest, OpensInFrontOfThePlayer) {
    frame();
    EXPECT_FALSE(map_.is_open());
    open();
    EXPECT_EQ(length(offset_between(map_.view()->middle(), kHere)), 0.0F);

    const auto& target = map_.target();
    const auto spot = target.hit(look_at(target, {0.5F, -0.5F}));
    ASSERT_TRUE(spot) << "it faces the player";
    EXPECT_NEAR(spot->right, 0.5F, 1e-3F);
    EXPECT_NEAR(target.centre.x() - kHead.x, -std::sin(kHead.yaw) * LargeMap::kMetresAway, 1e-4F);
    EXPECT_NEAR(std::hypot(target.up.x(), target.up.y(), target.up.z()), LargeMap::kRadiusMetres,
                1e-4F);
}

TEST_F(LargeMapTest, WhileItIsClosedAllPinchesAreForWalking) {
    open();
    const auto ray = look_at(map_.target(), {});
    map_.close();
    held_.walking = pinch(ray);
    frame();
    EXPECT_TRUE(pinches_.unclaimed().walking);
    map_.open(kHead, kHere);
    frame();
    EXPECT_TRUE(pinches_.unclaimed().walking) << "the player walks on with it";
}

TEST_F(LargeMapTest, TheLandFollowsTheHand) {
    open();
    held_.walking = pinch(look_at(map_.target(), {0.1F, 0}));
    frame();
    const auto& right = map_.target().right;
    for (auto step = 1; step <= 30; ++step) {
        held_.walking->x = 0.01F * static_cast<float>(step) * right.x() / LargeMap::kRadiusMetres;
        held_.walking->z = 0.01F * static_cast<float>(step) * right.z() / LargeMap::kRadiusMetres;
        frame();
    }
    const auto moved = offset_between(kHere, map_.view()->middle());
    const auto expected = 0.29F * MapGrip::kPullGain / LargeMap::kRadiusMetres * map_.view()->reach();
    EXPECT_LT(moved.x(), -0.9F * expected) << "what lies in the west comes into view";
    EXPECT_GT(moved.x(), -1.05F * expected);
    EXPECT_NEAR(moved.z(), 0.0F, 1.0F);
    EXPECT_FALSE(map_.take_held_spot());
}

TEST_F(LargeMapTest, TwoHandsZoom) {
    open();
    held_.walking = pinch(look_at(map_.target(), {-0.2F, 0}));
    held_.other = pinch(look_at(map_.target(), {0.2F, 0}));
    held_.other->x = 0.2F;
    frame();
    const auto before = map_.view()->reach();
    for (auto width = 0.2F; width < 0.4F; width += 0.005F) {
        held_.other->x = width;
        frame();
    }
    held_.other->x = 0.4F;
    frame();
    EXPECT_NEAR(map_.view()->reach(), before / 2, before * 0.01F);
    held_.other.reset();
    run(1.0F);
    EXPECT_FALSE(map_.take_held_spot()) << "the hand that stays asks nothing";
}

TEST_F(LargeMapTest, ALongPinchAsksAboutThePlaceUnderIt) {
    open();
    held_.walking = pinch(look_at(map_.target(), {0.5F, 0.25F}));
    run(MapGrip::kLongSeconds - 0.05F);
    EXPECT_FALSE(map_.take_held_spot());
    EXPECT_GT(map_.hold().seconds, 0.4F);
    std::optional<MapPoint> held;
    for (auto i = 0; i < 20 && !held; ++i) {
        frame();
        held = map_.take_held_spot();
    }
    ASSERT_TRUE(held);
    EXPECT_EQ(map_.hold().seconds, 0.0F);
    const auto offset = offset_between(kHere, map_.view()->place_at(*held));
    EXPECT_NEAR(offset.x(), 0.5F * MapView::kFirstMetres, 2.0F);
    EXPECT_NEAR(offset.z(), -0.25F * MapView::kFirstMetres, 2.0F);
    for (auto i = 0; i < 100; ++i) {
        frame();
        EXPECT_FALSE(map_.take_held_spot()) << "only once";
    }
}

TEST_F(LargeMapTest, TheClosingMarkClosesIt) {
    open();
    held_.walking = pinch(look_at(map_.target(), LargeMap::kClosingMark));
    frame();
    EXPECT_FALSE(map_.is_open());
    EXPECT_FALSE(pinches_.unclaimed().walking);
}

TEST_F(LargeMapTest, AShortPinchBesideClosesItButWalkingDoesNot) {
    open();
    const auto beside = look_at(map_.target(), {1.6F, 0});
    held_.walking = pinch(beside);
    run(0.1F);
    EXPECT_TRUE(pinches_.unclaimed().walking);
    held_.walking->z = -0.1F;
    run(0.1F);
    release();
    EXPECT_TRUE(map_.is_open()) << "the player walked a little";

    held_.walking = pinch(beside);
    run(1.0F);
    release();
    EXPECT_TRUE(map_.is_open());

    held_.walking = pinch(beside);
    run(0.1F);
    release();
    EXPECT_FALSE(map_.is_open());
}

/// How far the middle of the map is from the middle of the view, in degrees.
float degrees_aside(const RoundTarget& target, const HeadPose& head) {
    const auto yaw = std::atan2(head.x - target.centre.x(), head.z - target.centre.z());
    return std::abs(std::remainder(yaw - head.yaw, 2 * std::numbers::pi_v<float>)) * 180 /
           std::numbers::pi_v<float>;
}

TEST_F(LargeMapTest, OpensWhereTheHeadFacesThenWhicheverWayThatIs) {
    for (const auto turned : {0.0F, 90.0F, 180.0F, 270.0F}) {
        auto head = kHead;
        head.x += turned / 90;
        head.yaw = turned * std::numbers::pi_v<float> / 180;
        map_.open(head, kHere);
        EXPECT_NEAR(degrees_aside(map_.target(), head), 0.0F, 0.1F) << turned;
    }
}

TEST_F(LargeMapTest, GlidesAfterAHeadThatTurnsAway) {
    open();
    const auto follow = [&](const HeadPose& head, float seconds) {
        auto longest = 0.0F;
        for (auto passed = 0.0F; passed < seconds; passed += kFrame) {
            const auto before = map_.target().centre;
            pinches_.update(held_);
            map_.update(pinches_, kFrame, head);
            const auto& now = map_.target().centre;
            longest = std::max(longest, std::hypot(now.x() - before.x(), now.z() - before.z()));
            EXPECT_GT(std::hypot(now.x() - head.x, now.z() - head.z), 1.4F) << "round the player";
        }
        return longest;
    };
    EXPECT_EQ(follow(kHead, 1.0F), 0.0F);
    auto turned = kHead;
    turned.yaw += 0.6F;
    EXPECT_EQ(follow(turned, 2.0F), 0.0F) << "still in view";
    turned.yaw = kHead.yaw + 2.0F;
    held_.walking = pinch(look_at(map_.target(), {}));
    EXPECT_EQ(follow(turned, 0.3F), 0.0F) << "while a hand holds it";
    release();
    EXPECT_LT(follow(turned, 2.0F), 0.1F) << "softly";
    EXPECT_NEAR(degrees_aside(map_.target(), turned), 0.0F, 0.1F);
}

TEST_F(LargeMapTest, StaysWhereItIsOnAScreen) {
    open();
    const auto before = map_.target().centre;
    run(5.0F);
    EXPECT_EQ(map_.target().centre.x(), before.x());
    EXPECT_EQ(map_.target().centre.z(), before.z());
}

TEST_F(LargeMapTest, ZoomInAndZoomOutButtonsScaleWideEnoughForFarLands) {
    open();
    const auto initial = map_.view()->reach();
    EXPECT_GE(initial, 3'000.0F);
    held_.walking = pinch(look_at(map_.target(), LargeMap::kZoomOutMark));
    frame();
    EXPECT_TRUE(map_.is_open());
    EXPECT_FLOAT_EQ(map_.view()->reach(), initial * LargeMap::kButtonZoomFactor);
    release();
    held_.walking = pinch(look_at(map_.target(), LargeMap::kZoomInMark));
    frame();
    EXPECT_TRUE(map_.is_open());
    EXPECT_FLOAT_EQ(map_.view()->reach(), initial);
    release();
    map_.zoom(0.001F);
    EXPECT_FLOAT_EQ(map_.view()->reach(), MapView::kFurthestMetres);
    EXPECT_GE(MapView::kFurthestMetres, 64'000.0F);
}

}  // namespace
}  // namespace vw::client
