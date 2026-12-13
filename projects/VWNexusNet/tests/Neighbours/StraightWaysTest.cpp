#include <VWNexusNet/Neighbours/StraightWays.hpp>

#include <gtest/gtest.h>

#include <vector>

namespace vw::nexus {
namespace {

using namespace std::chrono_literals;

constexpr PlayerId kAnn{1};
constexpr PlayerId kBob{2};
const TunnelAddress kAnnsHome{0x0A410002};
const TunnelAddress kBobsHome{0x0A410003};

/// Two devices, and a network between them that the test may cut.
class StraightWaysTest : public ::testing::Test {
protected:
    StraightWaysTest() {
        ann_.replace({{kBobsHome, kBob}});
        bob_.replace({{kAnnsHome, kAnn}});
    }

    void pass(std::chrono::milliseconds time, bool gets_to_ann = true, bool gets_to_bob = true) {
        for (const auto end = now_ + time; now_ < end; now_ += 10ms) {
            ann_.greet(now_, [&](TunnelAddress to, const StraightWays::Greeting& greeting) {
                EXPECT_EQ(to, kBobsHome);
                EXPECT_FALSE(gets_to_bob && bob_.take(kAnnsHome, greeting, now_));
            });
            bob_.greet(now_, [&](TunnelAddress, const StraightWays::Greeting& greeting) {
                EXPECT_FALSE(gets_to_ann && ann_.take(kBobsHome, greeting, now_));
            });
        }
    }
    [[nodiscard]] bool is_open() const {
        return ann_.way_to(kBob, now_) && bob_.way_to(kAnn, now_);
    }

    TimePoint now_ = TimePoint{} + 1h;
    StraightWays ann_;
    StraightWays bob_;
};

TEST_F(StraightWaysTest, OpenOnceBothHearEachOther) {
    EXPECT_FALSE(is_open());
    pass(600ms);
    EXPECT_TRUE(is_open());
    EXPECT_EQ(ann_.way_to(kBob, now_), kBobsHome);
    EXPECT_FALSE(ann_.way_to(PlayerId{3}, now_));
}

TEST_F(StraightWaysTest, OneDirectionIsNoWay) {
    pass(2s, true, false);
    EXPECT_FALSE(ann_.way_to(kBob, now_)) << "Bob never heard Ann";
    EXPECT_FALSE(bob_.way_to(kAnn, now_));
}

TEST_F(StraightWaysTest, ABrokenWayIsNoticedWithinASecondAndHealsByItself) {
    pass(1s);
    ASSERT_TRUE(is_open());
    pass(1010ms, false, false);
    EXPECT_FALSE(ann_.way_to(kBob, now_));
    EXPECT_FALSE(bob_.way_to(kAnn, now_));
    pass(600ms);
    EXPECT_TRUE(is_open());
}

TEST_F(StraightWaysTest, FramesComeOnlyFromThoseIntroducedAndOnlySoMany) {
    const std::vector<std::byte> frame{std::byte{0x30}, std::byte{7}};
    const auto heard = ann_.take(kBobsHome, frame, now_);
    ASSERT_TRUE(heard);
    EXPECT_EQ(heard->first, kBob);
    EXPECT_EQ(heard->second.data(), frame.data());
    EXPECT_FALSE(ann_.take(kAnnsHome, frame, now_)) << "a stranger";
    EXPECT_FALSE(ann_.take(kBobsHome, {}, now_));

    auto taken = 0;
    for (auto i = 0; i < 1000; ++i) {
        taken += ann_.take(kBobsHome, frame, now_ + 500ms) ? 1 : 0;
    }
    EXPECT_EQ(taken, 159);
    EXPECT_TRUE(ann_.take(kBobsHome, frame, now_ + 1s));
}

TEST_F(StraightWaysTest, ANewIntroductionKeepsThoseWhoStay) {
    pass(1s);
    ann_.replace({{kBobsHome, kBob}, {kAnnsHome, PlayerId{3}}});
    EXPECT_TRUE(ann_.way_to(kBob, now_));
    ann_.replace({{kBobsHome, PlayerId{4}}});
    EXPECT_FALSE(ann_.way_to(PlayerId{4}, now_)) << "somebody else on the same device";
    ann_.replace({});
    EXPECT_FALSE(ann_.way_to(kBob, now_));
}

}  // namespace
}  // namespace vw::nexus
