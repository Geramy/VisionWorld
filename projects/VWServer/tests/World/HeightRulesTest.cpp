#include <VWServer/World/HeightRules.hpp>

#include <VWShared/Movement/JumpArc.hpp>
#include <VWShared/Movement/StandingHeight.hpp>
#include <VWShared/Terrain/TerrainChunk.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <functional>

namespace vw::server {
namespace {

using namespace std::chrono_literals;

/// Moves 30 times a second, with a height and the land below for every moment.
class HeightRulesTest : public testing::Test {
protected:
    using Course = std::function<float(float seconds)>;

    /// The time of the first refused move, or a negative number.
    float first_refusal(const Course& height, const Course& land, float seconds) {
        const auto start = now_;
        while (now_ - start < std::chrono::duration<float>{seconds}) {
            const auto before = now_;
            now_ += 33ms;
            const auto time = std::chrono::duration<float>(now_ - start).count();
            const auto next =
                HeightRules::after(footing_, before, height(time), land(time), scale_, now_);
            if (!next) {
                return time;
            }
            footing_ = *next;
        }
        return -1.0F;
    }

    static float level(float) { return 0.0F; }

    float scale_ = 1.0F;
    Footing footing_;
    TimePoint now_{1h};
};

TEST_F(HeightRulesTest, AllowsJumpAfterJumpForEverySize) {
    for (const auto scale : {0.2F, 1.0F, 5.0F}) {
        scale_ = scale;
        const auto jumps = [scale](float time) {
            return std::fmax(JumpArc::height_at(std::fmod(time, JumpArc::seconds(scale)), scale), 0.0F);
        };
        EXPECT_LT(first_refusal(jumps, level, 20), 0.0F) << scale;
    }
}

TEST_F(HeightRulesTest, RefusesToHangInTheAir) {
    const auto hang = [](float time) { return std::fmin(time * 3.0F, 0.75F); };
    const auto refused = first_refusal(hang, level, 5);
    EXPECT_GT(refused, 0.4F);
    EXPECT_LT(refused, 1.2F);
}

TEST_F(HeightRulesTest, RefusesToClimbFromJumpToJump) {
    // A new jump from the top of the last one.
    const auto flight = [](float time) {
        const auto half = JumpArc::seconds(1.0F) / 2.0F;
        return JumpArc::height(1.0F) * std::floor(time / half) +
               JumpArc::height_at(std::fmod(time, half), 1.0F);
    };
    EXPECT_GT(first_refusal(flight, level, 5), 0.0F);
    EXPECT_LT(footing_.ground_metres, 0.1F);
}

TEST_F(HeightRulesTest, AnExtraArcCannotStartFromStandingOrStartOverInTheAir) {
    now_ += 24h * 120; // A long-running server still checks millisecond timing.
    const auto takeoff = now_ + 400ms;
    EXPECT_FALSE(HeightRules::after({}, now_, 1.5F, 0, 1, takeoff,
                                    HeightRules::ExtraJump{0, 33ms, 33ms}));
    const Footing first{0, now_};
    EXPECT_FALSE(HeightRules::after(first, takeoff, 1.5F, 0, 1, takeoff + 33ms,
                                    HeightRules::ExtraJump{0.75F, 400ms, 2000ms}));
    const auto marked = HeightRules::after(first, takeoff, 1.1F, 0, 1, takeoff + 100ms,
                                           HeightRules::ExtraJump{0.75F, 400ms, 100ms});
    ASSERT_TRUE(marked);
    EXPECT_EQ(marked->took_off_at, takeoff);

    const auto low = HeightRules::after(*marked, takeoff + 100ms, 0.15F, 0, 1, takeoff + 400ms);
    ASSERT_TRUE(low);
    EXPECT_EQ(low->took_off_at, takeoff);
    EXPECT_FALSE(HeightRules::after(*low, takeoff + 400ms, 1.5F, 0, 1, takeoff + 1500ms,
                                    HeightRules::ExtraJump{0.15F, 400ms, 0ms}));

    const auto below = HeightRules::after(*low, takeoff + 400ms, -0.3F, 0, 1, takeoff + 1500ms);
    ASSERT_TRUE(below);
    EXPECT_EQ(below->took_off_at, takeoff) << "terrain slack is not a landing";

    const auto landed = HeightRules::after(*low, takeoff + 400ms, 0, 0, 1, takeoff + 1500ms);
    ASSERT_TRUE(landed);
    EXPECT_FALSE(landed->took_off_at);
}

TEST_F(HeightRulesTest, AReportedSecondPressCanFollowLostEarlyMovesButNotAnExpiredFlight) {
    const auto can_jump = HeightRules::after({}, now_, 0.45F, 0, 1, now_ + 132ms,
                                            HeightRules::ExtraJump{0, 66ms, 66ms});
    ASSERT_TRUE(can_jump);
    EXPECT_EQ(can_jump->took_off_at, now_ + 66ms);
    ASSERT_TRUE(can_jump->extra_origin);
    EXPECT_NEAR(*can_jump->extra_origin, JumpArc::height_at(0.066F, 1.0F), 0.001F);

    const Footing first{0, now_};
    EXPECT_FALSE(HeightRules::after(first, now_ + 100ms, 1.5F, 0, 1, now_ + 1400ms,
                                    HeightRules::ExtraJump{0.65F, 1400ms, 0ms}));
}

TEST_F(HeightRulesTest, AllowsToJumpOffACliffAndFallAllTheWay) {
    const auto afloat = standing_height(-60.0F, kSeaLevelMetres);
    const auto land = [&](float time) { return time < 0.2F ? 0.0F : afloat; };
    const auto fall = [&](float time) { return std::fmax(JumpArc::height_at(time, 1.0F), afloat); };
    EXPECT_LT(first_refusal(fall, land, 6), 0.0F);
    EXPECT_FLOAT_EQ(footing_.ground_metres, afloat) << "the water carries them";
}

TEST_F(HeightRulesTest, AllowsToJumpUpASlope) {
    const auto land = [](float time) { return 0.8F * time; };
    const auto jump = [&](float time) { return std::fmax(JumpArc::height_at(time, 1.0F), land(time)); };
    EXPECT_LT(first_refusal(jump, land, 3), 0.0F);
}

TEST_F(HeightRulesTest, ALostSecondInTheAirDoesNotKeepAnyoneThere) {
    ASSERT_TRUE(HeightRules::after({}, now_, 0.7F, 0, 1, now_ + 300ms));
    const Footing in_air{0.0F, now_};
    EXPECT_FALSE(HeightRules::after(in_air, now_, 0.7F, 0, 1, now_ + 1300ms));
    EXPECT_TRUE(HeightRules::after(in_air, now_, 0.0F, 0, 1, now_ + 1300ms)) << "landing";
}

TEST_F(HeightRulesTest, RefusesToGoBelowTheGroundAndKeepsSwimmersAfloat) {
    EXPECT_FALSE(HeightRules::after({}, now_, -2.0F, 0, 1, now_));
    const auto afloat = standing_height(-80.0F, kSeaLevelMetres);
    EXPECT_TRUE(HeightRules::after({}, now_, kSeaLevelMetres - 1.0F, afloat, 1, now_));
    EXPECT_FALSE(HeightRules::after({}, now_, -60.0F, afloat, 1, now_));
}

}  // namespace
}  // namespace vw::server
