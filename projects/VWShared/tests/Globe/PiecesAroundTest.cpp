#include <VWShared/Globe/PiecesAround.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <map>
#include <vector>

namespace vw::globe {
namespace {

/// Also both poles, and places where three pieces meet instead of four.
std::vector<Vector> directions() {
    std::vector<Vector> all{{0, 1, 0}, {0, -1, 0}, {1, 1, 1}, {-1, 1, -1}, {1, -1, 1}, {1, 0.02, 1}, {3, 2, 5}};
    for (auto& direction : all) {
        direction = direction.normalized();
    }
    return all;
}

/// Looks at all pieces, point by point along their sides.
TEST(PiecesAroundTest, FindsAllThatAreNear) {
    constexpr std::uint8_t kLevel = 3;
    constexpr auto kReach = 900'000.0;
    for (const auto& up : directions()) {
        const auto place = Place::above(up, 1.7);
        std::map<PieceId, double> found;
        auto last = 0.0;
        for (const auto& [piece, metres] : PiecesAround::within(kReach, place, kLevel)) {
            EXPECT_TRUE(found.emplace(piece, metres).second);
            EXPECT_GE(metres, last);
            last = metres;
        }
        for (std::uint8_t patch = 0; patch < PatchNet::kPatches; ++patch) {
            for (std::uint32_t i = 0; i < 64; ++i) {
                const PieceId piece{patch, kLevel, i % 8, i / 8};
                auto nearest = PieceId::containing(up, kLevel) == piece ? 0.0 : 1.0e9;
                for (std::uint32_t along = 0; along <= 128; along += 2) {
                    for (const auto& point : {piece.direction_at(along, 0), piece.direction_at(along, 128),
                                              piece.direction_at(0, along), piece.direction_at(128, along)}) {
                        nearest = std::min(nearest, (point - up).length() * Ball::kRadiusMetres);
                    }
                }
                EXPECT_NEAR(PiecesAround::metres_to(piece, place), nearest, 8'000.0);
                if (nearest < kReach - 8'000.0) {
                    EXPECT_TRUE(found.contains(piece));
                }
                if (nearest > kReach + 8'000.0) {
                    EXPECT_FALSE(found.contains(piece));
                }
            }
        }
    }
}

TEST(PiecesAroundTest, SeesAboutAsMuchLandEverywhere) {
    for (const auto& up : directions()) {
        const auto near = PiecesAround::within(512.0, Place::above(up, 0.0), PieceId::kFinest);
        EXPECT_GE(near.size(), 45U);
        EXPECT_LE(near.size(), 110U);
        EXPECT_EQ(near.front().metres, 0.0);
    }
}

TEST(PiecesAroundTest, CoversThePlanetWithSix) {
    EXPECT_EQ(PiecesAround::within(1.0e8, Place::above({0, 1, 0}, 0.0), 0).size(), 6U);
}

}  // namespace
}  // namespace vw::globe
