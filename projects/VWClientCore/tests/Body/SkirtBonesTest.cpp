#include "PlaneGround.hpp"

#include <VWClientCore/Body/BodyMath.hpp>
#include <VWClientCore/Body/BodyMotion.hpp>
#include <VWClientCore/Body/SkirtBones.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace vw::client {
namespace {

using avatar::Bone;
using avatar::HelperBone;
using avatar::Rotation;
using avatar::Vector3;
using body::about_x;
using body::degrees;

class SkirtBonesTest : public testing::Test {
protected:
    using Sheets = std::array<SkirtBones::Placed, SkirtBones::kCount>;

    /// Angles in degrees, to the front.
    [[nodiscard]] Sheets with(float left_thigh, float right_thigh, float left_shin, float right_shin,
                              const SkirtBones::Placed& hips) const {
        const auto leg = [&](float angle) { return hips.turn * about_x(-degrees(angle)); };
        return SkirtBones::of(hips, {leg(left_thigh), leg(right_thigh), leg(left_shin), leg(right_shin)}, rest_);
    }
    [[nodiscard]] Sheets with(float left_thigh, float right_thigh, float left_shin, float right_shin) const {
        return with(left_thigh, right_thigh, left_shin, right_shin, {.turn = {}, .place = rest_.hips});
    }
    static const SkirtBones::Placed& at(const Sheets& sheets, HelperBone helper) {
        return sheets[static_cast<std::size_t>(helper)];
    }
    /// How far a sheet points to the front, in degrees.
    static float forward(const Sheets& sheets, HelperBone helper) {
        const auto down = at(sheets, helper).turn.turn({0.0F, -1.0F, 0.0F});
        return std::atan2(down.z, -down.y) * 180.0F / body::kPi;
    }
    static float apart(const Rotation& a, const Rotation& b) {
        const auto turn = a.inverse() * b;
        return 2.0F * std::asin(std::min(1.0F, body::length({turn.x, turn.y, turn.z})));
    }
    /// The most that one part of the skirt turned from one picture to the next.
    static float change(const Sheets& a, const Sheets& b) {
        auto most = 0.0F;
        for (std::size_t i = 0; i < a.size(); ++i) {
            most = std::max(most, apart(a[i].turn, b[i].turn));
        }
        return most;
    }

    BodyShape shape_;
    SkirtBones::Rest rest_{
        .hips = shape_.place(Bone::Hips),
        .top = body::mix(shape_.place(Bone::LeftUpperLeg), shape_.place(Bone::RightUpperLeg), 0.5F),
        .knees = body::mix(shape_.place(Bone::LeftLowerLeg), shape_.place(Bone::RightLowerLeg), 0.5F)};
};

TEST_F(SkirtBonesTest, HangsStraightAtRest) {
    const auto sheets = with(0.0F, 0.0F, 0.0F, 0.0F);
    for (std::size_t i = 0; i < sheets.size(); ++i) {
        const auto helper = avatar::Skeleton::kHelpers.id_at(i);
        EXPECT_LT(std::abs(forward(sheets, helper)), 3.0F);
        EXPECT_LT(body::length(sheets[i].place - rest_.of(helper)), 0.025F);
    }
}

TEST_F(SkirtBonesTest, LiesAroundBothLegs) {
    for (float left = -50.0F; left <= 90.0F; left += 10.0F) {
        for (float right = -50.0F; right <= 90.0F; right += 10.0F) {
            const auto sheets = with(left, right, left - 20.0F, right - 20.0F);
            EXPECT_GE(forward(sheets, HelperBone::SkirtFront), std::max(left, right));
            EXPECT_LE(forward(sheets, HelperBone::SkirtBack), std::min(left, right));
            EXPECT_LT(forward(sheets, HelperBone::SkirtFront), std::max(left, right) + 9.0F);
        }
    }
}

TEST_F(SkirtBonesTest, FallsFromTheKneesOfSomebodyWhoSits) {
    const auto sheets = with(90.0F, 90.0F, 0.0F, 0.0F);
    EXPECT_NEAR(forward(sheets, HelperBone::SkirtFront), 90.0F, 3.0F);
    EXPECT_NEAR(forward(sheets, HelperBone::SkirtFrontLow), 0.0F, 3.0F);
    const auto thigh = rest_.top.y - rest_.knees.y;
    EXPECT_NEAR(at(sheets, HelperBone::SkirtFrontLow).place.z, rest_.top.z + thigh, 0.03F);
}

TEST_F(SkirtBonesTest, TurnsWithTheBody) {
    const SkirtBones::Placed leaning{.turn = body::about_y(1.0F) * about_x(0.4F), .place = {0.2F, 0.8F, 0.1F}};
    const auto upright = with(40.0F, -20.0F, 10.0F, -60.0F);
    const auto sheets = with(40.0F, -20.0F, 10.0F, -60.0F, leaning);
    for (std::size_t i = 0; i < sheets.size(); ++i) {
        EXPECT_LT(apart(sheets[i].turn, leaning.turn * upright[i].turn), 0.002F);
        EXPECT_LT(body::length(sheets[i].place - leaning.place - leaning.turn.turn(upright[i].place - rest_.hips)),
                  0.0005F);
    }
}

TEST_F(SkirtBonesTest, StaysCalmWhenTheOtherLegTakesTheLead) {
    constexpr int kParts = 2000;
    // A wide step, with legs that point straight back, and a squat.
    const auto step = [this](float way) {
        const auto swing = std::sin(way * body::kFullTurn);
        const auto lag = std::sin(way * body::kFullTurn - 1.0F);
        return with(90.0F * swing, -90.0F * swing, 60.0F * lag - 40.0F, -60.0F * lag - 40.0F);
    };
    const auto squat = [this](float way) {
        const auto deep = 1.0F - std::cos(way * body::kFullTurn);
        return with(60.0F * deep, 58.0F * deep, -25.0F * deep, -24.0F * deep);
    };
    const auto most = degrees(90.0F) * body::kFullTurn / kParts * 1.1F + 0.001F;
    for (int i = 0; i < kParts; ++i) {
        const auto from = static_cast<float>(i) / kParts;
        const auto to = static_cast<float>(i + 1) / kParts;
        EXPECT_LT(change(step(from), step(to)), most) << from;
        EXPECT_LT(change(squat(from), squat(to)), most) << from;
    }
}

TEST_F(SkirtBonesTest, StaysCalmWhenALegIsRaisedToTheSide) {
    const auto raised = [this](float wobble) {
        const auto leg = body::about_y(degrees(wobble)) * body::about_z(degrees(90.0F + wobble));
        return SkirtBones::of({.turn = {}, .place = rest_.hips}, {leg, {}, leg, {}}, rest_);
    };
    for (float wobble = -3.0F; wobble < 3.0F; wobble += 0.1F) {
        EXPECT_LT(change(raised(wobble), raised(wobble + 0.1F)), degrees(1.0F)) << wobble;
    }
}

TEST_F(SkirtBonesTest, MovesNoFasterThanTheLegsOfSomebodyWhoRuns) {
    constexpr auto kSeconds = 1.0F / 90.0F;
    const PlaneGround ground{0.0F, 0.0F};
    for (const auto speed : {1.4F, 4.5F}) {
        BodyMotion motion{shape_, 1};
        BodyPlace place;
        Sheets before{};
        std::array<Rotation, 4> legs_before{};
        for (int i = 0; i < 360; ++i) {
            place.feet.z -= speed * kSeconds;
            motion.advance({.place = place, .metres_up = 0.0F, .somebody = {}, .seconds = kSeconds}, ground);
            const auto& pose = motion.pose();
            const auto left = pose.rotation(Bone::LeftUpperLeg);
            const auto right = pose.rotation(Bone::RightUpperLeg);
            const std::array legs{left, right, left * pose.rotation(Bone::LeftLowerLeg),
                                  right * pose.rotation(Bone::RightLowerLeg)};
            const auto now =
                SkirtBones::of({.turn = {}, .place = rest_.hips}, {legs[0], legs[1], legs[2], legs[3]}, rest_);
            if (i > 0) {
                auto most = 0.0F;
                for (std::size_t leg = 0; leg < legs.size(); ++leg) {
                    most = std::max(most, apart(legs[leg], legs_before[leg]));
                }
                EXPECT_LT(change(before, now), most * 1.1F + 0.002F) << speed << " m/s, picture " << i;
            }
            before = now;
            legs_before = legs;
        }
    }
}

}  // namespace
}  // namespace vw::client
