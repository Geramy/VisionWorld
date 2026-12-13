#include "../World/TestWorld.hpp"

#include <VWPhysics/Contacts/ShapeTouch.hpp>
#include <VWPhysics/Core/Moving.hpp>
#include <VWPhysics/Walking/Mover.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <random>

namespace vw::physics::test {
namespace {

constexpr float kRadius = PersonSize{}.radius;

/// A level place with walls and steps. Sizes are whole ones, places those of the middle.
class MoverTest : public testing::Test {
protected:
    void put_box(const Real3& size, double east, double north, double bottom,
                 Motion motion = Motion::Fixed, float turned = 0.0F) {
        const auto up = Real3::from(field_.up);
        BodyKind kind{.shape = kUnitBox, .material = kWood, .motion = motion, .scale = size};
        ASSERT_EQ(world_.put({.card = {BodyId{next_++}, kBox},
                              .made = kind,
                              .place = field_.beside(east, north, bottom + 0.5 * size.y),
                              .turn = field_.turn().turned_by(up * turned)}),
                  Refusal::None);
    }
    /// So many steps of 3 cm towards (east, north).
    [[nodiscard]] globe::Place walk(globe::Place feet, double east, double north, int steps) {
        Mover mover{world_, PersonSize{}, field_.up};
        const auto way = Real3::from((field_.east * east + field_.north * north).normalized());
        for (int i = 0; i < steps; ++i) {
            feet = moved_on(feet, mover.allowed(feet, way * 0.03F));
        }
        return feet;
    }
    [[nodiscard]] double east_of(const globe::Place& place) const {
        return (place - field_.beside(0.0, 0.0, 0.0)).dot(field_.east);
    }
    [[nodiscard]] double north_of(const globe::Place& place) const {
        return (place - field_.beside(0.0, 0.0, 0.0)).dot(field_.north);
    }

    Field field_;
    WorldState world_{catalogue(), Settings{}};
    std::uint32_t next_ = 0;
};

TEST_F(MoverTest, NothingNearChangesNothing) {
    Mover mover{world_, PersonSize{}, field_.up};
    const auto step = Real3::from(field_.east) * 0.031F;
    const auto gone = mover.allowed(field_.beside(0.0, 0.0, 0.0), step);
    EXPECT_EQ(gone, step);
}

TEST_F(MoverTest, AWallStopsAndIsSlidAlong) {
    put_box({0.2F, 3.0F, 10.0F}, 2.0, 0.0, 0.0);
    const auto stopped = walk(field_.beside(0.0, 0.0, 0.0), 1.0, 0.0, 200);
    EXPECT_NEAR(east_of(stopped), 1.9 - kRadius - 0.01, 0.003);
    EXPECT_NEAR(north_of(stopped), 0.0, 0.003);
    const auto slid = walk(field_.beside(0.0, 0.0, 0.0), 1.0, 1.0, 150);
    EXPECT_NEAR(east_of(slid), 1.9 - kRadius - 0.01, 0.003);
    // All of the part along the wall is left.
    EXPECT_NEAR(north_of(slid), 150 * 0.03 * 0.70710678, 0.02);
}

TEST_F(MoverTest, ACornerHoldsWithoutShaking) {
    put_box({0.2F, 3.0F, 10.0F}, 2.0, 0.0, 0.0);
    put_box({10.0F, 3.0F, 0.2F}, 0.0, 2.0, 0.0);
    const auto feet = walk(field_.beside(0.0, 0.0, 0.0), 1.0, 0.8, 300);
    EXPECT_NEAR(east_of(feet), 1.9 - kRadius - 0.01, 0.003);
    EXPECT_NEAR(north_of(feet), 1.9 - kRadius - 0.01, 0.003);
    const auto later = walk(feet, 1.0, 0.8, 1);
    EXPECT_LT((later - feet).length(), 0.0005);
}

TEST_F(MoverTest, ADoorLetsPeopleThroughAndAGapDoesNot) {
    put_box({0.2F, 3.0F, 4.0F}, 2.0, 2.4, 0.0);
    put_box({0.2F, 3.0F, 4.0F}, 2.0, -2.4, 0.0);
    EXPECT_GT(east_of(walk(field_.beside(0.0, 0.05, 0.0), 1.0, 0.0, 150)), 4.0);
    // Now 40 cm are left.
    put_box({0.2F, 3.0F, 0.4F}, 2.0, 0.2, 0.0);
    EXPECT_LT(east_of(walk(field_.beside(0.0, 0.05, 0.0), 1.0, 0.0, 150)), 2.0);
}

TEST_F(MoverTest, AKerbIsClimbedAndATableIsNot) {
    put_box({2.0F, 0.3F, 2.0F}, 2.0, 0.0, 0.0);
    put_box({2.0F, 0.6F, 2.0F}, -2.0, 0.0, 0.0);
    const auto on_kerb = walk(field_.beside(0.0, 0.0, 0.0), 1.0, 0.0, 60);
    EXPECT_NEAR(east_of(on_kerb), 1.8, 0.01);
    const Mover mover{world_, PersonSize{}, field_.up};
    const auto floor = mover.floor_at(on_kerb, 0.1F);
    ASSERT_TRUE(floor);
    EXPECT_NEAR(*floor, 0.3F, 0.001F);
    EXPECT_FALSE(mover.floor_at(field_.beside(0.0, 0.0, 0.0), 0.1F));
    EXPECT_GT(east_of(walk(field_.beside(0.0, 0.0, 0.0), -1.0, 0.0, 60)), -1.0);
    // From above the table holds them.
    EXPECT_NEAR(mover.floor_at(field_.beside(-2.0, 0.0, 1.0), 1.0F).value_or(9.0F), -0.4F, 0.001F);
}

TEST_F(MoverTest, WhoeverIsInsideCanLeaveAndIsNotPushed) {
    put_box({2.0F, 3.0F, 2.0F}, 0.0, 0.0, 0.0);
    Mover mover{world_, PersonSize{}, field_.up};
    const auto inside = field_.beside(0.7, 0.0, 0.0);
    EXPECT_EQ(mover.allowed(inside, {}), Real3{});
    EXPECT_GT(east_of(walk(inside, 1.0, 0.0, 60)), 2.0);
    EXPECT_NEAR(east_of(walk(inside, -1.0, 0.0, 30)), 0.7, 0.002);
}

TEST_F(MoverTest, OnlyWhatIsHeavyStopsPeople) {
    put_box({0.4F, 0.9F, 0.4F}, 1.0, 0.0, 0.0, Motion::Free);
    EXPECT_GT(east_of(walk(field_.beside(0.0, 0.0, 0.0), 1.0, 0.0, 100)), 2.5);
    put_box({1.5F, 1.5F, 1.5F}, -2.0, 0.0, 0.0, Motion::Free);
    EXPECT_GT(east_of(walk(field_.beside(0.0, 0.0, 0.0), -1.0, 0.0, 100)), -1.3);
}

TEST_F(MoverTest, AHeadMeetsTheCeiling) {
    put_box({4.0F, 0.2F, 4.0F}, 0.0, 0.0, 2.2);
    const Mover mover{world_, PersonSize{}, field_.up};
    EXPECT_NEAR(mover.room_above(field_.beside(0.0, 0.0, 0.0), 0.75F), 0.5F, 0.001F);
    EXPECT_EQ(mover.room_above(field_.beside(5.0, 0.0, 0.0), 0.75F), 0.75F);
    // Also when they touch it already, or are a little too high.
    EXPECT_NEAR(mover.room_above(field_.beside(0.0, 0.0, 0.5), 0.1F), 0.0F, 0.001F);
    EXPECT_EQ(mover.room_above(field_.beside(0.0, 0.0, 0.55), 0.1F), 0.0F);
}

TEST_F(MoverTest, NobodyGetsIntoAnythingInAMaze) {
    std::mt19937 random{11};
    std::uniform_real_distribution<float> any{0.0F, 1.0F};
    for (int i = 0; i < 60; ++i) {
        const auto east = 12.0 * any(random) - 6.0;
        const auto north = 12.0 * any(random) - 6.0;
        if (std::abs(east) > 1.5 || std::abs(north) > 1.5) {
            put_box({0.3F + any(random), 2.0F, 0.3F + 2.0F * any(random)}, east, north, 0.0,
                    Motion::Fixed, 3.0F * any(random));
        }
    }
    auto feet = field_.beside(0.0, 0.0, 0.0);
    const auto person = Shape::capsule(0.425F, kRadius);
    const auto upright = Turn::upright(Real3::from(field_.up));
    float deepest = 1.0F;
    double furthest = 0.0;
    for (int turn = 0; turn < 300; ++turn) {
        feet = walk(feet, any(random) - 0.5F, any(random) - 0.5F, 40);
        furthest = std::max({furthest, std::abs(east_of(feet)), std::abs(north_of(feet))});
        const auto middle = moved_on(feet, Real3::from(field_.up) * 1.025F);
        world_.each_near(Bounds::around(middle, {2, 2, 2}, {2, 2, 2}),
                         [&](const Body& body, const Stand& stand) {
                             Manifold touch;
                             touch.offset = Real3::from(stand.place - middle);
                             if (ShapeTouch::find(person, upright, body.shape, stand.turn, {},
                                                  0.0F, touch)) {
                                 deepest = std::min(deepest, touch.points[0].gap);
                             }
                         });
    }
    EXPECT_GT(deepest, -0.002F);
    EXPECT_GT(furthest, 3.0);
}

TEST(SlideTest, ASoftBarrierGivesWay) {
    std::array<Barrier, 1> person{{{.normal = {-1.0F, 0.0F, 0.0F}, .most_push = 0.01F}}};
    const auto step = Slide::along({0.03F, 0.0F, 0.0F}, person);
    EXPECT_NEAR(step.x, 0.02F, 1.0e-5F);
}

}  // namespace
}  // namespace vw::physics::test
