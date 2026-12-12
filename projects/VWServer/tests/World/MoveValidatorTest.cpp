#include <VWServer/World/MoveValidator.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

namespace vw::server {
namespace {

using namespace std::chrono_literals;

constexpr TimePoint kStart{};

class MoveValidatorTest : public testing::Test {
protected:
    bool allows(float metres, Duration after, std::uint32_t sequence = 1, float speed = 0) {
        const auto position = moved_by(rules_.spawn, {metres, 0, 0});
        return validator_.allows(session_, {sequence, 0, position, {speed, 0, 0}, 0}, kStart + after);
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
