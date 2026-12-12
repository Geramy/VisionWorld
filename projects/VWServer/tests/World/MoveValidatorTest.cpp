#include <VWServer/World/MoveValidator.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <limits>

namespace vw::server {
namespace {

using namespace std::chrono_literals;

constexpr TimePoint kStart{};

class MoveValidatorTest : public testing::Test {
protected:
    bool allows(float metres, Duration after, std::uint32_t sequence = 1, float speed = 0) {
        const auto position = moved_by(rules_.spawn, {metres, 0, 0});
        return validator_
            .budget_after(session_, {sequence, 0, position, {speed, 0, 0}, 0}, kStart + after)
            .has_value();
    }

    WorldRules rules_;
    MoveValidator validator_{rules_};
    PlayerSession session_{PlayerId{1}, PeerId{1}, "Ada", rules_.spawn, kStart};
};

TEST_F(MoveValidatorTest, LimitsDistanceByTime) {
    EXPECT_TRUE(allows(6.0F, 100ms));
    EXPECT_FALSE(allows(7.0F, 100ms));
    EXPECT_FALSE(allows(5000.0F, 100ms));
}

TEST_F(MoveValidatorTest, StandingStillDoesNotSaveUpAJump) {
    EXPECT_TRUE(allows(60.0F, 1h));
    EXPECT_FALSE(allows(61.0F, 1h));
}

TEST_F(MoveValidatorTest, ManySmallMovesGoNoFurtherThanOneLargeOne) {
    auto metres = 0.0F;
    auto sequence = 0U;
    for (auto now = kStart; now <= kStart + 6s; now += 10ms) {
        for (int i = 0; i < 400; ++i) {
            const wire::Move move{++sequence, 0, moved_by(rules_.spawn, {metres + 0.49F, 0, 0}), {}, 0};
            if (const auto budget = validator_.budget_after(session_, move, now)) {
                session_.accept(move, now, *budget);
                metres += 0.49F;
            }
        }
    }
    EXPECT_GT(metres, 355.0F);
    EXPECT_LE(metres, 360.5F);
}

TEST_F(MoveValidatorTest, ALatePacketDoesNotHoldUpSomeoneAtTopSpeed) {
    auto sequence = 0U;
    // Ten moves arrive together each time, after a moment of standing still.
    for (int i = 1; i <= 720; ++i) {
        const auto arrives = kStart + 50ms + (i + 9) / 10 * 10 * 14ms;
        const wire::Move move{++sequence, 0, moved_by(rules_.spawn, {0.014F * 60 * static_cast<float>(i), 0, 0}), {60, 0, 0}, 0};
        const auto budget = validator_.budget_after(session_, move, arrives);
        ASSERT_TRUE(budget) << i;
        session_.accept(move, arrives, *budget);
    }
}

TEST_F(MoveValidatorTest, RefusesNumbersThatAreNone) {
    constexpr auto kNone = std::numeric_limits<float>::quiet_NaN();
    const wire::WorldPosition nowhere{0, 0, wire::Vec3{kNone, kNone, kNone}};
    EXPECT_FALSE(validator_.budget_after(session_, {1, 0, nowhere, {}, 0}, kStart + 100ms));
    EXPECT_FALSE(allows(0, 100ms, 1, kNone));
}

TEST_F(MoveValidatorTest, LimitsClaimedSpeed) {
    EXPECT_TRUE(allows(1.0F, 100ms, 1, 60.0F));
    EXPECT_FALSE(allows(1.0F, 100ms, 1, 61.0F));
}

TEST_F(MoveValidatorTest, RefusesOldAndRepeatedMoves) {
    session_.accept({5, 0, rules_.spawn, {}, 0}, kStart);
    EXPECT_FALSE(allows(0, 100ms, 4));
    EXPECT_FALSE(allows(0, 100ms, 5));
    EXPECT_TRUE(allows(0, 100ms, 6));
}

TEST_F(MoveValidatorTest, SequenceMayWrapAround) {
    EXPECT_FALSE(session_.is_newer(0xFFFFFFFFU));
    session_.accept({0x7FFFFFFFU, 0, rules_.spawn, {}, 0}, kStart);
    session_.accept({0xFFFFFFFEU, 0, rules_.spawn, {}, 0}, kStart);
    EXPECT_TRUE(session_.is_newer(1));
}

}  // namespace
}  // namespace vw::server
