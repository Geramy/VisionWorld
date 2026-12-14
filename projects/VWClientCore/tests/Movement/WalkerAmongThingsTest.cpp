#include <VWClientCore/Movement/ThingsInTheWay.hpp>
#include <VWClientCore/Movement/Walker.hpp>
#include <VWClientCore/World/FrameTurn.hpp>
#include <VWPhysics/World/WorldState.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <random>

namespace vw::client {
namespace {

constexpr float kFrameSeconds = 1.0F / 90.0F;
constexpr physics::KindId kBlock{1};
constexpr physics::ShapeId kUnit{1};
constexpr physics::MaterialId kStone{1};
constexpr WalkInput kForwards{.forward = 1.0F};
/// Where nothing is turned as the planet is.
const Scene kScene{position_of(globe::Place::above({0.6, 0.64, -0.48}, 0.0))};

/// Hills with a lake, or level.
class Land : public IGround<Land> {
public:
    explicit Land(float hills) : hills_(hills) {}

private:
    friend IGround<Land>;

    [[nodiscard]] GroundPoint do_at(float x, float z) const {
        return {hills_ * (std::sin(0.1F * x) + std::cos(0.07F * z) - 1.0F),
                0.1F * hills_ * std::cos(0.1F * x), -0.07F * hills_ * std::sin(0.07F * z)};
    }
    [[nodiscard]] float do_sea_level() const { return -4.0F; }

    float hills_;
};

[[nodiscard]] physics::Catalogue catalogue() {
    physics::Catalogue all;
    EXPECT_EQ(all.add(kStone, physics::Material{}), physics::Refusal::None);
    EXPECT_EQ(all.add(kUnit, physics::Shape::box({0.5F, 0.5F, 0.5F})), physics::Refusal::None);
    physics::BodyKind block;
    block.shape = kUnit;
    block.material = kStone;
    block.motion = physics::Motion::Fixed;
    EXPECT_EQ(all.add(kBlock, block), physics::Refusal::None);
    return all;
}

class WalkerAmongThingsTest : public testing::Test {
protected:
    WalkerAmongThingsTest() { things_.see_from(kScene); }

    static constexpr PlayerStance kInRoom{0.5F, 0.0F, 0.0F};

    /// `size` from side to side, and `bottom` above the level of the sea.
    void put(const physics::Real3& size, float x, float bottom, float z) {
        physics::BodyKind kind;
        kind.shape = kUnit;
        kind.material = kStone;
        kind.motion = physics::Motion::Fixed;
        kind.scale = size;
        ASSERT_EQ(world_.put({.card = {physics::BodyId{next_++}, kBlock},
                              .made = kind,
                              .place = place_of(kScene.at({x, bottom + 0.5F * size.y, z})),
                              .turn = FrameTurn::of(kScene.frame())}),
                  physics::Refusal::None);
    }

    template <typename Moved>
    static PlayerStance walk(Moved& walker, const WalkInput& input, float seconds) {
        for (auto left = seconds; left > 0.0F; left -= kFrameSeconds) {
            walker.step(input, kInRoom, kFrameSeconds);
        }
        return walker.room().to_world(kInRoom);
    }

    physics::WorldState world_{catalogue(), physics::Settings{}};
    ThingsInTheWay things_{world_};
    std::uint32_t next_ = 0;
};

/// Walking must feel just as it did before there were things.
TEST_F(WalkerAmongThingsTest, WithNothingNearEveryWalkIsTheSameToTheLastBit) {
    put({5.0F, 5.0F, 5.0F}, 500.0F, 0.0F, 500.0F);
    const Land land{6.0F};
    std::mt19937 random{5};
    std::uniform_real_distribution<float> any{0.0F, 1.0F};
    for (const auto scale : {1.0F, 2.5F}) {
        Walker alone{land};
        Walker among{land, things_};
        alone.set_scale(scale);
        among.set_scale(scale);
        WalkInput input;
        for (int frame = 0; frame < 20'000; ++frame) {
            input.jump = {.jumps = any(random) < 0.005F,
                          .own_metres_up = any(random) < 0.1F ? 0.2F * any(random) : 0.0F};
            const bool turns = any(random) < 0.01F;
            if (any(random) < 0.02F) {
                input.forward = 2.0F * any(random) - 1.0F;
                input.right = 2.0F * any(random) - 1.0F;
                input.run = any(random);
            }
            const PlayerStance in_room{0.3F * any(random), 0.3F * any(random), any(random)};
            const auto seconds = kFrameSeconds * (0.5F + any(random));
            input.yaw_speed_right = turns ? std::numbers::pi_v<float> / (6.0F * seconds) : 0.0F;
            alone.step(input, in_room, seconds);
            among.step(input, in_room, seconds);
            ASSERT_EQ(alone.room().x(), among.room().x()) << frame;
            ASSERT_EQ(alone.room().z(), among.room().z()) << frame;
            ASSERT_EQ(alone.room().height(), among.room().height()) << frame;
            ASSERT_EQ(alone.room().yaw(), among.room().yaw()) << frame;
            ASSERT_EQ(alone.view_height(), among.view_height()) << frame;
            ASSERT_EQ(alone.metres_up(), among.metres_up()) << frame;
        }
    }
}

TEST_F(WalkerAmongThingsTest, AWallStopsThemWithoutTurningTheView) {
    put({10.0F, 3.0F, 0.2F}, 0.0F, 0.0F, -3.0F);
    const Land level{0.0F};
    Walker walker{level, things_};
    const auto yaw = walker.room().yaw();
    const auto place = walk(walker, kForwards, 6.0F);
    EXPECT_NEAR(place.z, -2.9F + 0.26F, 0.005F);
    EXPECT_EQ(walker.room().yaw(), yaw);
    EXPECT_FLOAT_EQ(walker.view_height(), 0.0F);
}

TEST_F(WalkerAmongThingsTest, AKerbLiftsTheViewSoftly) {
    put({10.0F, 0.3F, 10.0F}, 0.0F, 0.0F, -7.0F);
    const Land level{0.0F};
    Walker walker{level, things_};
    auto before = walker.view_height();
    auto fastest = 0.0F;
    for (int frame = 0; frame < 360; ++frame) {
        walker.step(kForwards, kInRoom, kFrameSeconds);
        fastest = std::max(fastest, std::abs(walker.view_height() - before) / kFrameSeconds);
        before = walker.view_height();
    }
    EXPECT_NEAR(walker.room().height(), 0.3F, 0.001F);
    EXPECT_NEAR(walker.view_height(), 0.3F, 0.02F);
    EXPECT_LT(fastest, 1.0F);
}

TEST_F(WalkerAmongThingsTest, AJumpEndsBelowACeiling) {
    const Land level{0.0F};
    const auto highest = [&](auto& walker, bool adds_jump) {
        walk(walker, {}, 0.1F);
        walker.step({.jump = {.jumps = true}}, kInRoom, kFrameSeconds);
        auto most = 0.0F;
        for (int frame = 0; frame < 180; ++frame) {
            const auto second = adds_jump && frame == 8;
            walker.step({.jump = {.jumps = second, .controller_press = second}}, kInRoom, kFrameSeconds);
            if (second) { EXPECT_TRUE(walker.second_jump()); }
            most = std::max(most, walker.metres_up());
        }
        EXPECT_EQ(walker.metres_up(), 0.0F);
        return most;
    };
    Walker in_the_open{level, things_};
    const auto open = highest(in_the_open, false);
    EXPECT_GT(open, 0.25F);
    put({4.0F, 0.2F, 4.0F}, 0.0F, 1.8F, 0.0F);
    Walker inside{level, things_};
    EXPECT_NEAR(highest(inside, false), 0.1F, 0.02F);
    EXPECT_NEAR(highest(inside, true), 0.1F, 0.02F);
}

}  // namespace
}  // namespace vw::client
