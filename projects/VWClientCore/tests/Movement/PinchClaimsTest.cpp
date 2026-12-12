#include <VWClientCore/Movement/PinchClaims.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

Pinch pinch(std::uint32_t number, float x = 0.0F) {
    return {.number = number, .x = x};
}

TEST(PinchClaimsTest, AClaimCountsInTheSameFrame) {
    PinchClaims claims;
    claims.update({.walking = pinch(1), .other = std::nullopt});
    ASSERT_TRUE(claims.unclaimed().walking);
    claims.claim(1);
    EXPECT_FALSE(claims.unclaimed().walking);
    ASSERT_TRUE(claims.claimed().walking);
}

TEST(PinchClaimsTest, TheClaimedPinchMovesOnUnseenByOthersUntilItEnds) {
    PinchClaims claims;
    claims.update({.walking = pinch(1), .other = std::nullopt});
    claims.claim(1);
    claims.update({.walking = pinch(1, 0.2F), .other = std::nullopt});
    EXPECT_FALSE(claims.unclaimed().walking);
    EXPECT_FLOAT_EQ(claims.claimed().walking->x, 0.2F);
    claims.update({});
    EXPECT_FALSE(claims.claimed().walking);
    claims.update({.walking = pinch(2), .other = std::nullopt});
    EXPECT_TRUE(claims.unclaimed().walking);
    EXPECT_FALSE(claims.claimed().walking);
}

TEST(PinchClaimsTest, TheOtherHandStaysFree) {
    PinchClaims claims;
    claims.update({.walking = pinch(1), .other = pinch(2)});
    claims.claim(2);
    EXPECT_EQ(claims.unclaimed().walking->number, 1U);
    EXPECT_FALSE(claims.unclaimed().other);
    EXPECT_EQ(claims.claimed().other->number, 2U);
}

TEST(PinchClaimsTest, BothHandsCanBeClaimed) {
    PinchClaims claims;
    claims.update({.walking = pinch(1), .other = std::nullopt});
    claims.claim(1);
    claims.update({.walking = pinch(1), .other = pinch(2)});
    claims.claim(2);
    EXPECT_FALSE(claims.unclaimed().walking);
    EXPECT_FALSE(claims.unclaimed().other);
    EXPECT_TRUE(claims.claimed().walking && claims.claimed().other);
}

TEST(PinchClaimsTest, NobodyCanClaimAPinchThatIsNotThere) {
    PinchClaims claims;
    claims.claim(1);
    claims.update({.walking = pinch(1), .other = std::nullopt});
    EXPECT_TRUE(claims.unclaimed().walking);
}

}  // namespace
}  // namespace vw::client
