#include "../Body/PlaneGround.hpp"

#include <VWClientCore/Body/BodyMotion.hpp>
#include <VWClientCore/Movement/WalkTo.hpp>
#include <VWClientCore/Movement/Walker.hpp>
#include <VWClientCore/World/AvatarMotion.hpp>
#include <VWClientCore/World/SceneFollower.hpp>
#include <VWClientCore/World/Whereabouts.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

constexpr float kFrameSeconds = 1.0F / 90.0F;
constexpr std::uint16_t kTicksPerSecond = 30;
constexpr PlayerStance kInRoom{0.5F, -0.25F, 0.0F};
constexpr PlayerId kGrace{2};
const wire::WorldPosition kStart{7, -3, wire::Vec3{1000, 0, 5}};

/// A run across the world with a friend beside, seen in one scene all the way or in one that
/// moves along.
class Walkers {
public:
    explicit Walkers(bool moves_along) : moves_along_(moves_along) {}

    void step() {
        if (moves_along_) {
            carry();
        }
        walker_.step(walk_.update(here(), friends_.poses(), kFrameSeconds), kInRoom, kFrameSeconds);
        if (frame_++ % (90 / kTicksPerSecond) == 0) {
            hear_of_grace();
        }
        friends_.advance(kFrameSeconds);
        const auto& seen = friends_.poses().front();
        body_.advance({.place = {.feet = {seen.offset.x(), seen.offset.y(), seen.offset.z()}, .yaw = seen.yaw},
                       .somebody = {},
                       .seconds = kFrameSeconds},
                      ground_);
    }
    void walk_to(float x, float z) {
        walk_.begin({.yaw = std::atan2(-x, -z), .place = {{x, z}}}, here(), true);
    }

    [[nodiscard]] wire::WorldPosition player() const { return in_world(here().x, here().z); }
    [[nodiscard]] wire::WorldPosition grace() const { return in_world(friends_.poses().front().offset); }
    [[nodiscard]] wire::WorldPosition foot(std::size_t foot) const {
        const auto& place = body_.feet()[foot].print.place;
        return in_world(place.x, place.z);
    }
    [[nodiscard]] float speed() const { return walker_.metres_per_second(); }
    [[nodiscard]] float stride() const { return friends_.poses().front().stride; }
    [[nodiscard]] int moves() const { return moves_; }
    [[nodiscard]] float furthest() const { return furthest_; }

private:
    [[nodiscard]] PlayerStance here() const { return walker_.room().to_world(kInRoom); }
    [[nodiscard]] wire::WorldPosition in_world(float x, float z) const {
        return moved_by(whereabouts_.origin(), {x, 0, z});
    }
    [[nodiscard]] wire::WorldPosition in_world(const wire::Vec3& place) const {
        return in_world(place.x(), place.z());
    }

    void carry() {
        if (const auto move = whereabouts_.follow(here())) {
            walker_.carry(*move);
            walk_.carry(*move);
            friends_.carry(*move);
            body_.carry(*move);
            ++moves_;
        }
        furthest_ = std::max({furthest_, std::abs(here().x), std::abs(here().z)});
    }

    /// She runs along at 5 m/s, in a bend.
    void hear_of_grace() {
        const auto seconds = static_cast<float>(++tick_) / kTicksPerSecond;
        const auto place = moved_by(kStart, {3.0F + 5.0F * seconds, 0, 4.0F * std::sin(seconds)});
        const wire::AvatarState avatar{static_cast<std::uint64_t>(kGrace), tick_, place,
                                       {5, 0, 4.0F * std::cos(seconds)}, 0, 1};
        friends_.add({.visit = 1,
                      .server_tick = tick_,
                      .tick_rate_hz = kTicksPerSecond,
                      .start = kStart,
                      .avatars = {avatar},
                      .names = {"Grace"},
                      .sightings = {{avatar, tick_}}},
                     whereabouts_.origin());
    }

    bool moves_along_;
    Whereabouts whereabouts_{kStart};
    PlaneGround ground_{0.0F, 0.0F};
    Walker<PlaneGround> walker_{ground_};
    WalkTo walk_;
    AvatarMotion friends_;
    BodyMotion body_{BodyShape{}, 1};
    std::uint32_t tick_ = 0;
    int frame_ = 0;
    int moves_ = 0;
    float furthest_ = 0.0F;
};

float apart(const wire::WorldPosition& a, const wire::WorldPosition& b) {
    return length(offset_between(a, b));
}

TEST(SceneMoveTest, NobodySeesThatTheSceneMovesAlong) {
    Walkers still{false};
    Walkers moving{true};
    still.walk_to(170.0F, -90.0F);
    moving.walk_to(170.0F, -90.0F);
    constexpr float kRounding = 0.002F;
    for (int frame = 0; frame < 90 * 60; ++frame) {
        still.step();
        moving.step();
        ASSERT_LT(apart(still.player(), moving.player()), kRounding) << frame;
        ASSERT_LT(apart(still.grace(), moving.grace()), kRounding) << frame;
        ASSERT_LT(apart(still.foot(0), moving.foot(0)), kRounding) << frame;
        ASSERT_LT(apart(still.foot(1), moving.foot(1)), kRounding) << frame;
        ASSERT_NEAR(still.speed(), moving.speed(), 0.01F) << frame;
        ASSERT_NEAR(std::remainder(still.stride() - moving.stride(), body::kFullTurn), 0.0F, 0.01F) << frame;
    }
    EXPECT_LT(apart(moving.player(), moved_by(kStart, {170, 0, -90})), 1.0F) << "they arrived";
    EXPECT_GT(moving.moves(), 4);
    EXPECT_LT(moving.furthest(), Whereabouts::kSceneMetres + 0.5F);
}

TEST(SceneMoveTest, FollowersHearOfEachMoveOnce) {
    SceneFollower follower;
    EXPECT_FALSE(follower.follow(kStart));
    EXPECT_FALSE(follower.follow(kStart));
    const auto move = follower.follow(moved_by(kStart, {32, 0, -64}));
    ASSERT_TRUE(move);
    EXPECT_FLOAT_EQ((*move)(wire::Vec3{1, 2, 3}).x(), -31.0F);
    EXPECT_FLOAT_EQ((*move)(wire::Vec3{1, 2, 3}).y(), 2.0F);
    EXPECT_FLOAT_EQ((*move)(wire::Vec3{1, 2, 3}).z(), 67.0F);
    EXPECT_FALSE(follower.follow(moved_by(kStart, {32, 0, -64})));
}

}  // namespace
}  // namespace vw::client
