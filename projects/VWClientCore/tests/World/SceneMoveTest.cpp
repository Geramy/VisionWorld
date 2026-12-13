#include "Cities.hpp"
#include "../Body/PlaneGround.hpp"

#include <VWClientCore/Body/BodyMotion.hpp>
#include <VWClientCore/Movement/WalkTo.hpp>
#include <VWClientCore/Movement/Walker.hpp>
#include <VWClientCore/World/AvatarMotion.hpp>
#include <VWClientCore/World/SceneFollower.hpp>
#include <VWClientCore/World/Whereabouts.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace vw::client {
namespace {

constexpr float kFrameSeconds = 1.0F / 90.0F;
constexpr std::uint16_t kTicksPerSecond = 30;
constexpr PlayerStance kInRoom{0.5F, -0.25F, 0.0F};
constexpr PlayerId kGrace{2};
const wire::WorldPosition kStart = kCities.place(7, -3, {1000, 0, 5});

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
        // On the sea, as the plane of a scene rises above it.
        return at_height(whereabouts_.scene().at({x, 0, z}), 0.0F);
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
                     whereabouts_.scene());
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

/// Two runs that are compared frame by frame. They drift apart by some millimetres, as a
/// place that is counted from 200 m away is rounded to 0.015 mm in each of 10,000 frames, and
/// to less when the scene moves along. Nobody sees that, but a jump would be seen.
class Drift {
public:
    void note(const wire::WorldPosition& still, const wire::WorldPosition& moving) {
        const auto now = offset_between(still, moving);
        const wire::Vec3 change{now.x() - last_.x(), now.y() - last_.y(), now.z() - last_.z()};
        jump_ = std::max(jump_, length(change));
        most_ = std::max(most_, length(now));
        last_ = now;
    }
    [[nodiscard]] float jump() const { return jump_; }
    [[nodiscard]] float most() const { return most_; }

private:
    wire::Vec3 last_{};
    float jump_ = 0.0F;
    float most_ = 0.0F;
};

TEST(SceneMoveTest, NobodySeesThatTheSceneMovesAlong) {
    Walkers still{false};
    Walkers moving{true};
    still.walk_to(170.0F, -90.0F);
    moving.walk_to(170.0F, -90.0F);
    std::array<Drift, 4> drifts;
    const auto goal = moved_by(kStart, {170, 0, -90});
    for (int frame = 0; frame < 90 * 120 && apart(moving.player(), goal) > 1.0F; ++frame) {
        still.step();
        moving.step();
        drifts[0].note(still.player(), moving.player());
        drifts[1].note(still.grace(), moving.grace());
        drifts[2].note(still.foot(0), moving.foot(0));
        drifts[3].note(still.foot(1), moving.foot(1));
        ASSERT_NEAR(still.speed(), moving.speed(), 0.01F) << frame;
        ASSERT_NEAR(std::remainder(still.stride() - moving.stride(), body::kFullTurn), 0.0F, 0.01F) << frame;
    }
    for (const auto& drift : drifts) {
        EXPECT_LT(drift.jump(), 0.0005F);
        EXPECT_LT(drift.most(), 0.03F);
    }
    EXPECT_LE(apart(moving.player(), goal), 1.0F) << "they arrived";
    EXPECT_GT(moving.moves(), 4);
    EXPECT_LT(moving.furthest(), Whereabouts::kSceneMetres + 0.5F);
}

TEST(SceneMoveTest, FollowersHearOfEachMoveOnce) {
    SceneFollower follower;
    EXPECT_FALSE(follower.follow(Scene{kStart}));
    EXPECT_FALSE(follower.follow(Scene{kStart}));
    const auto move = follower.follow(Scene{moved_by(kStart, {32, 0, -64})});
    ASSERT_TRUE(move);
    // The axes lean a little, as the ball is round.
    EXPECT_NEAR((*move)(wire::Vec3{1, 2, 3}).x(), -31.0F, 0.001F);
    EXPECT_NEAR((*move)(wire::Vec3{1, 2, 3}).y(), 2.0F, 0.002F);
    EXPECT_NEAR((*move)(wire::Vec3{1, 2, 3}).z(), 67.0F, 0.001F);
    EXPECT_FALSE(follower.follow(Scene{moved_by(kStart, {32, 0, -64})}));
}

}  // namespace
}  // namespace vw::client
