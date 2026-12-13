#include <VWShared/Terrain/LandSight.hpp>
#include <VWShared/Terrain/LandSpot.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <set>

namespace vw {
namespace {

using globe::PieceId;

/// In the middle of a patch, beside an edge, in a corner where three meet, and at both poles.
std::vector<PieceId> places() {
    constexpr auto kLast = (1U << PieceId::kFinest) - 1;
    return {{0, PieceId::kFinest, 7'000, 9'000}, {2, PieceId::kFinest, kLast, 5'000},
            {4, PieceId::kFinest, 0, 0},         PieceId::containing({0, 1, 0}, PieceId::kFinest),
            PieceId::containing({1e-5, -1, 1e-5}, PieceId::kFinest)};
}

TEST(LandSightTest, IsAllLandAroundSomeoneWhereverTheyAre) {
    for (const auto& middle : places()) {
        const auto seen = LandSight::around(middle);
        ASSERT_FALSE(seen.empty());
        EXPECT_EQ(seen.front(), middle);
        EXPECT_EQ(std::set(seen.begin(), seen.end()).size(), seen.size()) << "each once";
        EXPECT_TRUE(std::ranges::all_of(seen, [](const auto& piece) {
            return piece.is_valid() && piece.level == PieceId::kFinest;
        }));
        // In every direction the ground is there as far as promised.
        const auto here = middle_of(middle);
        for (auto east = -450.0F; east <= 450.0F; east += 50.0F) {
            for (auto south = -450.0F; south <= 450.0F; south += 50.0F) {
                if (east * east + south * south > 450.0F * 450.0F) {
                    continue;
                }
                const auto piece = LandSpot::at(moved_by(here, {east, 0, south})).piece;
                EXPECT_NE(std::ranges::find(seen, piece), seen.end()) << east << ", " << south;
            }
        }
    }
}

TEST(LandSightTest, KeepsLandALittleLonger) {
    for (const auto& middle : places()) {
        for (const auto& piece : LandSight::around(middle)) {
            EXPECT_TRUE(LandSight::keeps(piece, middle));
            // One step on, nothing that was just sent is taken away.
            EXPECT_TRUE(LandSight::keeps(piece, middle.beyond(globe::PatchNet::Side::LastColumn)));
        }
        const auto far = LandSpot::at(moved_by(middle_of(middle), {1'000, 0, 0})).piece;
        EXPECT_FALSE(LandSight::keeps(far, middle));
    }
}

}  // namespace
}  // namespace vw
