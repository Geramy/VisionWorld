#include <VWClientCore/Land/FarChoice.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

constexpr double kTileMetres = 1'024.0;
constexpr std::size_t kMany = 1'000;

class FarChoiceTest : public testing::Test {
protected:
    FarChoiceTest() {
        for (std::size_t i = 0; i < details_.size(); ++i) {
            const auto more = 10.0F * static_cast<float>(i);
            details_[i] = {0.0F, 400.0F, 900.0F + more, 1'500.0F + more, 2'500.0F + more};
        }
    }

    /// Straight ahead, beginning on the tile.
    static PieceShape::Vector place(double walked) { return {walked, 0.0, 500.0}; }
    bool update(FarChoice& choice, double walked, std::size_t& left, float nearness = 1.0F) const {
        return choice.update({shape_, details_, kReach}, {place(walked), walked, nearness}, left);
    }
    [[nodiscard]] auto fresh(double walked, float nearness = 1.0F) const {
        FarChoice choice;
        auto left = kMany;
        EXPECT_TRUE(update(choice, walked, left, nearness));
        EXPECT_EQ(left, kMany);
        return choice.cells();
    }

    static constexpr float kReach = 3'000.0F;
    PieceShape shape_ = PieceShape::flat({}, kTileMetres);
    FarChoice::Details details_{};
};

TEST_F(FarChoiceTest, LandFurtherAwayHasWiderCellsAndThenNone) {
    EXPECT_EQ(fresh(500.0)[0], 2);
    EXPECT_EQ(fresh(500.0)[27], 1);
    EXPECT_EQ(fresh(1'500.0)[0], 4);
    EXPECT_EQ(fresh(3'200.0)[0], 0);
    EXPECT_EQ(fresh(3'200.0)[7], 8);
}

TEST_F(FarChoiceTest, WhoWantsToSeeMoreGetsFinerCells) {
    EXPECT_EQ(fresh(1'500.0, 2.5F)[0], 2);
    EXPECT_EQ(fresh(1'500.0, 0.7F)[0], 8);
}

TEST_F(FarChoiceTest, AWalkShowsWhatAFreshLookWouldShowAndPicturesLookAtFewBlocks) {
    FarChoice kept;
    auto left = kMany;
    update(kept, 0.0, left);
    std::size_t looked_at = 0;
    std::size_t most = 0;
    std::size_t late = 0;
    constexpr double kStep = 0.02;
    for (double walked = kStep; walked < 4'500.0; walked += kStep) {
        left = kMany;
        update(kept, walked, left);
        looked_at += kMany - left;
        most = std::max(most, kMany - left);
        if (std::fmod(walked, 50.0) < kStep) {
            const auto now = fresh(walked);
            for (std::size_t i = 0; i < now.size(); ++i) {
                late += kept.cells()[i] == now[i] ? 0 : 1;
            }
        }
    }
    // 90 looks at 64 blocks, of which some have a change within the next 4 m.
    EXPECT_LT(late, 90U);
    EXPECT_LE(most, 64U);
    EXPECT_LT(looked_at, 8'000U);
}

TEST_F(FarChoiceTest, WhoIsDueWaitsWhenAPictureHasLookedAtEnough) {
    FarChoice kept;
    std::size_t left = 0;
    // New blocks have to be looked at.
    EXPECT_TRUE(update(kept, 0.0, left));
    const auto before = kept.cells();
    EXPECT_FALSE(update(kept, 2'600.0, left));
    EXPECT_EQ(kept.cells(), before);
    for (int picture = 0; picture < 13; ++picture) {
        left = 5;
        update(kept, 2'600.0, left);
        EXPECT_EQ(left, picture < 12 ? 0U : 1U);
    }
    EXPECT_EQ(kept.cells(), fresh(2'600.0));
}

}  // namespace
}  // namespace vw::client
