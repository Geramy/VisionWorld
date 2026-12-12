#include "Walkabout.hpp"

#include <VWShared/Avatar/IPoseSource.hpp>
#include <VWShared/Movement/JumpArc.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using avatar::Bone;
using avatar::Vector3;

constexpr std::array kToes{Bone::LeftToes, Bone::RightToes};
constexpr std::array kAnkles{Bone::LeftFoot, Bone::RightFoot};

float apart(const Vector3& a, const Vector3& b) {
    return body::length(a - b);
}
float turn_of(const avatar::Rotation& a, const avatar::Rotation& b) {
    const auto same = std::abs(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w);
    return 2.0F * std::acos(std::min(same, 1.0F));
}

struct Way {
    const char* name;
    float speed;
    float turn;
    float rise_x;
    float rise_z;
    float scale;
    float direction = 0.0F;
};

class BodyMotionTest : public testing::TestWithParam<Way> {
protected:
    BodyMotionTest() { person_.go_towards(GetParam().direction); }

    Walkabout person_{3, PlaneGround{GetParam().rise_x, GetParam().rise_z}, GetParam().scale};
};

TEST_P(BodyMotionTest, BallOfAFootOnTheGroundStaysWhereItIs) {
    const auto& way = GetParam();
    person_.go(way.speed, 2.0F, way.turn);
    auto last = person_.motion().feet();
    std::array<Vector3, 2> toes{person_.bone(kToes[0]), person_.bone(kToes[1])};
    int compared = 0;
    for (int frame = 0; frame < 400; ++frame) {
        person_.step(way.speed, way.turn);
        const auto feet = person_.motion().feet();
        for (std::size_t foot = 0; foot < 2; ++foot) {
            const auto now = person_.bone(kToes[foot]);
            // While it rolls off the heel the ball of the foot comes down, as it should.
            if (feet[foot].is_down && last[foot].is_down && last[foot].roll >= 0.0F && feet[foot].roll >= 0.0F) {
                EXPECT_LT(apart(now, toes[foot]), 0.003F * way.scale) << "frame " << frame;
                ++compared;
            }
            toes[foot] = now;
        }
        last = feet;
    }
    EXPECT_GT(compared, 130);
}

TEST_P(BodyMotionTest, FeetNeitherSinkIntoTheGroundNorHoverAboveIt) {
    const auto& way = GetParam();
    const BodyShape shape;
    const auto steep = std::hypot(way.rise_x, way.rise_z);
    for (int frame = 0; frame < 700; ++frame) {
        person_.step(way.speed, way.turn);
        const auto feet = person_.motion().feet();
        for (std::size_t foot = 0; foot < 2; ++foot) {
            const auto toes = person_.height(kToes[foot]) / way.scale;
            const auto ankle = person_.height(kAnkles[foot]) / way.scale;
            EXPECT_GT(toes, shape.place(kToes[foot]).y - 0.02F - 0.03F * steep) << "frame " << frame;
            EXPECT_GT(ankle, shape.place(kAnkles[foot]).y - 0.02F - 0.06F * steep) << "frame " << frame;
            if (feet[foot].is_down && feet[foot].roll >= 0.0F) {
                EXPECT_LT(toes, shape.place(kToes[foot]).y + 0.02F + 0.05F * steep) << "frame " << frame;
            }
        }
    }
}

TEST_P(BodyMotionTest, HipsDoNotFollowAFootThatIsTooFarAway) {
    const auto& way = GetParam();
    const auto steep = std::hypot(way.rise_x, way.rise_z);
    for (int frame = 0; frame < 900; ++frame) {
        // A jump in the middle of it, and afterwards on at the same speed.
        const auto seconds = static_cast<float>(frame - 400) * Walkabout::kFrameSeconds;
        person_.step(way.speed, way.turn, std::max(JumpArc::height_at(std::max(seconds, 0.0F), way.scale), 0.0F));
        EXPECT_GT(person_.motion().pose().hips().y, 0.82F - 0.3F * steep) << "frame " << frame;
    }
}

TEST_P(BodyMotionTest, NoJointJumps) {
    const auto& way = GetParam();
    auto last = person_.motion().pose();
    auto hips = person_.motion().pose().hips();
    auto pace = 0.0F;
    for (int frame = 0; frame < 900; ++frame) {
        // Standing, going, and standing again.
        const bool goes = frame > 200 && frame < 600;
        pace += ((goes ? 1.0F : 0.0F) - pace) * body::share_of_way(Walkabout::kFrameSeconds, 0.15F);
        person_.step(way.speed * pace, way.turn * pace);
        const auto& pose = person_.motion().pose();
        for (std::size_t i = 0; i < avatar::Skeleton::kBones.size(); ++i) {
            const auto bone = avatar::Skeleton::kBones.id_at(i);
            EXPECT_LT(turn_of(pose.rotation(bone), last.rotation(bone)), body::degrees(22.0F))
                << avatar::Skeleton::kBones[bone].name << " in frame " << frame;
        }
        EXPECT_LT(apart(pose.hips(), hips), 0.032F) << "frame " << frame;
        hips = pose.hips();
        last = pose;
    }
}

INSTANTIATE_TEST_SUITE_P(Ways, BodyMotionTest,
                         testing::Values(Way{"Strolling", 0.6F, 0.0F, 0.0F, 0.0F, 1.0F},
                                         Way{"Walking", 1.4F, 0.0F, 0.0F, 0.0F, 1.0F},
                                         Way{"Bend", 1.2F, 0.7F, 0.0F, 0.0F, 1.0F},
                                         Way{"Running", 3.2F, 0.0F, 0.0F, 0.0F, 1.0F},
                                         Way{"Uphill", 1.2F, 0.0F, 0.0F, -0.25F, 1.0F},
                                         Way{"Downhill", 1.2F, 0.0F, 0.0F, 0.25F, 1.0F},
                                         Way{"AcrossAHill", 1.2F, 0.0F, 0.3F, 0.0F, 1.0F},
                                         Way{"OnTheSpot", 0.0F, 1.5F, 0.0F, 0.0F, 1.0F},
                                         Way{"RunningFast", 5.2F, 0.0F, 0.0F, 0.0F, 1.0F},
                                         Way{"Backwards", 1.8F, 0.0F, 0.0F, 0.0F, 1.0F, body::kPi},
                                         Way{"RunningBackwards", 3.6F, 0.0F, 0.0F, 0.0F, 1.0F, body::kPi},
                                         Way{"Sideways", 1.8F, 0.0F, 0.0F, 0.0F, 1.0F, body::kPi / 2.0F},
                                         Way{"Giant", 14.0F, 0.0F, 0.0F, 0.0F, 10.0F}),
                         [](const auto& way) { return std::string{way.param.name}; });

TEST(BodyMotionStandingTest, FeetStayWhereTheyAreAndTheChestBreathes) {
    Walkabout person;
    person.go(0.0F, 1.0F);
    const auto foot = person.bone(Bone::LeftToes);
    const auto first = person.motion().pose().rotation(Bone::UpperChest);
    auto widest = 0.0F;
    for (int frame = 0; frame < 900; ++frame) {
        person.step(0.0F);
        EXPECT_LT(apart(person.bone(Bone::LeftToes), foot), 0.002F);
        widest = std::max(widest, turn_of(person.motion().pose().rotation(Bone::UpperChest), first));
    }
    EXPECT_GT(widest, body::degrees(0.5F));
    EXPECT_LT(widest, body::degrees(12.0F));
}

TEST(BodyMotionStandingTest, EyesAreWhereTheServerThinksTheyAre) {
    Walkabout person;
    for (int frame = 0; frame < 900; ++frame) {
        person.step(0.0F);
        EXPECT_NEAR(person.bone(Bone::LeftEye).y, avatar::Skeleton::kEyeHeightMetres, 0.04F);
    }
}

TEST(BodyMotionStandingTest, PeopleAreNotInStep) {
    Walkabout one{1};
    Walkabout two{2};
    auto differences = 0.0F;
    for (int frame = 0; frame < 900; ++frame) {
        one.step(1.3F);
        two.step(1.3F);
        differences = std::max(differences, turn_of(one.motion().pose().rotation(Bone::LeftUpperLeg),
                                                    two.motion().pose().rotation(Bone::LeftUpperLeg)));
    }
    EXPECT_GT(differences, body::degrees(10.0F));
}

TEST(BodyMotionStandingTest, SomeonePutElsewhereStandsThereAtOnce) {
    Walkabout person;
    person.go(1.4F, 1.0F);
    person.put_at({500.0F, 0.0F, -300.0F});
    for (const auto bone : kToes) {
        EXPECT_LT(apart(person.bone(bone), person.place().feet), 0.4F);
    }
}

TEST(BodyMotionStandingTest, FeetHangInAJump) {
    Walkabout person;
    person.go(0.0F, 0.5F);
    for (int frame = 0; frame < 30; ++frame) {
        person.step(0.0F, 0.0F, 0.4F);
    }
    const auto height = person.height(Bone::LeftToes);
    EXPECT_GT(height, 0.3F);
    EXPECT_LT(height, 0.6F);
    person.go(0.0F, 1.0F);
    EXPECT_NEAR(person.height(Bone::LeftToes), BodyShape{}.place(Bone::LeftToes).y, 0.01F);
}

/// As a headset would know it.
class TrackedHead : public avatar::IPoseSource<TrackedHead> {
public:
    static constexpr auto kPart = avatar::BodyPart::Head;

private:
    friend IPoseSource<TrackedHead>;
    [[nodiscard]] avatar::Certainty do_certainty() const { return avatar::Certainty::Tracked; }
    void do_write(avatar::BodyPose& pose) const { pose.turn(Bone::Head, body::about_y(0.5F)); }
};

TEST(BodyMotionStandingTest, ASourceThatKnowsBetterReplacesItsPart) {
    Walkabout person;
    person.go(1.0F, 1.0F);
    auto pose = person.motion().pose();
    const auto leg = pose.rotation(Bone::LeftUpperLeg);
    const TrackedHead head;
    EXPECT_TRUE(head.write_to(pose));
    EXPECT_LT(turn_of(pose.rotation(Bone::Head), body::about_y(0.5F)), 0.001F);
    EXPECT_LT(turn_of(pose.rotation(Bone::LeftUpperLeg), leg), 0.001F);
}

}  // namespace
}  // namespace vw::client
