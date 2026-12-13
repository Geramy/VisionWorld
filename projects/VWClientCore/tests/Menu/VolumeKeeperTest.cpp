#include <VWClientCore/Menu/VolumeKeeper.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

constexpr VolumeKeeper::Scene kMissing{.is_wanted = true, .has_volume = false, .is_useful = false};
constexpr VolumeKeeper::Scene kUseful{.is_wanted = true, .has_volume = true, .is_useful = true};
constexpr VolumeKeeper::Scene kUseless{.is_wanted = true, .has_volume = true, .is_useful = false};
constexpr VolumeKeeper::Scene kUnwanted{.is_wanted = false, .has_volume = true, .is_useful = false};

class VolumeKeeperTest : public testing::Test {
protected:
    /// The first second at which it asks for something, from `now_` on.
    double asks(const VolumeKeeper::Scene& scene, WindowStep step, double longest = 60) {
        for (const auto end = now_ + longest; now_ < end; now_ += 0.25) {
            if (const auto next = keeper_.next(scene, now_); next != WindowStep::None) {
                EXPECT_EQ(next, step);
                return now_;
            }
        }
        return -1;
    }

    VolumeKeeper keeper_;
    double now_ = 100;
};

TEST_F(VolumeKeeperTest, OpensWhenItIsWantedAndAsksAgain) {
    EXPECT_EQ(asks(kMissing, WindowStep::Open), 100);
    now_ += 0.25;
    EXPECT_EQ(asks(kMissing, WindowStep::Open), 102);
}

TEST_F(VolumeKeeperTest, ClosesWhenItIsNotWanted) {
    EXPECT_EQ(asks(kUnwanted, WindowStep::Close), 100);
}

TEST_F(VolumeKeeperTest, StaysWhileItIsUseful) {
    EXPECT_EQ(asks(kUseful, WindowStep::Close), -1);
}

TEST_F(VolumeKeeperTest, OpensAnewForAPlayerWhoHasTurnedRound) {
    EXPECT_EQ(asks(kUseful, WindowStep::Close, 5), -1);
    const auto turned = now_;
    const auto closes = asks(kUseless, WindowStep::Close);
    EXPECT_NEAR(closes - turned, VolumeKeeper::kPatienceSeconds, 0.3);
    now_ += 0.25;
    EXPECT_EQ(asks(kMissing, WindowStep::Open), closes + 0.25);
}

TEST_F(VolumeKeeperTest, TriesLessOftenWhenItDoesNotHelp) {
    const auto first = asks(kUseless, WindowStep::Close);
    asks(kMissing, WindowStep::Open);
    const auto second = asks(kUseless, WindowStep::Close);
    asks(kMissing, WindowStep::Open);
    const auto third = asks(kUseless, WindowStep::Close);
    EXPECT_GE(second - first, VolumeKeeper::kFirstWaitSeconds);
    EXPECT_GE(third - second, 2 * VolumeKeeper::kFirstWaitSeconds);
}

}  // namespace
}  // namespace vw::client
