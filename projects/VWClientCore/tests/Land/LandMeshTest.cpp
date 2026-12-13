#include <VWClientCore/Land/LandMesh.hpp>

#include "HillyLand.hpp"

#include <VWClientCore/Land/LandGround.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <optional>

namespace vw::client {
namespace {

/// Cells along a side, which count as metres here.
constexpr auto kSize = static_cast<float>(globe::PieceId::kCells);
constexpr auto kStraight = 0.0015F;

struct Corner {
    float x;
    float z;
    float height;
};

/// One chunk as the graphics chip draws it.
class DrawnChunk {
public:
    DrawnChunk(const TerrainMap& land, const globe::PieceId& id, std::size_t level)
        : points_(LandMesh::points(*land.find(id), land)), triangles_(LandMesh::triangles(level)) {}

    /// The height of the drawn surface, found from its triangles alone. Skirts stand
    /// upright, so they cover no place.
    [[nodiscard]] std::optional<float> height_at(float x, float z) const {
        for (std::size_t i = 0; i < triangles_.size(); i += 3) {
            const auto a = corner(triangles_[i]);
            const auto b = corner(triangles_[i + 1]);
            const auto c = corner(triangles_[i + 2]);
            const auto area = (b.x - a.x) * (c.z - a.z) - (c.x - a.x) * (b.z - a.z);
            if (area == 0.0F) {
                continue;
            }
            const auto to_b = ((x - a.x) * (c.z - a.z) - (c.x - a.x) * (z - a.z)) / area;
            const auto to_c = ((b.x - a.x) * (z - a.z) - (x - a.x) * (b.z - a.z)) / area;
            constexpr float kAlmost = -1e-5F;
            if (to_b >= kAlmost && to_c >= kAlmost && to_b + to_c <= 1.0F - kAlmost) {
                return a.height + (b.height - a.height) * to_b + (c.height - a.height) * to_c;
            }
        }
        return std::nullopt;
    }

    [[nodiscard]] const std::vector<LandVertex>& points() const { return points_; }
    [[nodiscard]] const std::vector<std::uint32_t>& triangles() const { return triangles_; }

private:
    [[nodiscard]] Corner corner(std::size_t point) const {
        const auto place = LandMesh::place_of(point);
        return {static_cast<float>(place.x), static_cast<float>(place.z), points_[point].height};
    }

    std::vector<LandVertex> points_;
    std::vector<std::uint32_t> triangles_;
};

class LandMeshTest : public testing::Test {
protected:
    static inline const globe::PieceId kPiece = HillyLand::piece(0, 0);
    static inline const globe::PieceId kEast = HillyLand::piece(1, 0);

    /// How far above what is drawn there someone stands, as the walker asks for it.
    [[nodiscard]] float standing_over(const globe::PieceId& piece, float x, float z, float drawn) const {
        const auto direction = piece.direction_at({static_cast<double>(x), static_cast<double>(z)});
        const auto place = scene_.from(position_of(globe::Place::above(direction, double{drawn})));
        const auto ground = ground_.at(place.x(), place.z());
        EXPECT_TRUE(ground.is_known);
        return ground.height - place.y();
    }

    TerrainMap land_ = HillyLand::chunks(2, 2);
    Scene scene_{position_of(globe::Place::above(kPiece.direction_at(64, 64), 0.0))};
    LandGround ground_{land_, scene_};
};

TEST_F(LandMeshTest, PeopleStandExactlyOnWhatIsDrawn) {
    for (const auto& id : {kPiece, kEast, HillyLand::piece(0, 1)}) {
        const DrawnChunk drawn{land_, id, 0};
        // Uneven steps meet cells everywhere, on both sides of their diagonals. Both
        // ends are included almost, so the edges shared with neighbours are too.
        for (auto z = 0.01F; z < kSize; z += 9.14F) {
            for (auto x = 0.01F; x < kSize; x += 10.665F) {
                ASSERT_NEAR(standing_over(id, x, z, *drawn.height_at(x, z)), 0.0F, kStraight) << x << ", " << z;
            }
        }
    }
}

TEST_F(LandMeshTest, NeighboursMeetAtTheirEdge) {
    const DrawnChunk west{land_, kPiece, 0};
    const DrawnChunk east{land_, kEast, 0};
    for (auto z = 0.1F; z <= kSize; z += 3.3F) {
        EXPECT_NEAR(*west.height_at(kSize, z), *east.height_at(0, z), 1e-4F);
        EXPECT_NEAR(standing_over(kPiece, kSize - 0.0001F, z, *west.height_at(kSize, z)), 0.0F, kStraight);
    }
}

TEST_F(LandMeshTest, CoarseCellsTouchTheGroundAtEveryCorner) {
    for (std::size_t level = 0; level < LandMesh::kLevels; ++level) {
        const DrawnChunk drawn{land_, kPiece, level};
        for (const auto point : drawn.triangles()) {
            if (point < LandMesh::kGridPoints) {
                const auto place = LandMesh::place_of(point);
                const auto cell = std::size_t{1} << level;
                ASSERT_EQ(place.x % cell + place.z % cell, 0U);
                ASSERT_EQ(drawn.points()[point].height, land_.find(kPiece)->sample(place.x, place.z));
            }
        }
    }
}

/// A crack would open where one chunk draws the shared edge higher than its
/// neighbour. The skirt of the higher one must reach down to the lower line.
TEST_F(LandMeshTest, SkirtsCloseEveryCrackBetweenLevels) {
    const auto points = LandMesh::points(*land_.find(kPiece), land_);
    const auto line_at = [&](std::size_t first, std::size_t level, float along) {
        const auto cell = std::size_t{1} << level;
        const auto from = std::min(static_cast<std::size_t>(along) / cell * cell,
                                   LandMesh::kPointsPerSide - 1 - cell);
        const auto share = (along - static_cast<float>(from)) / static_cast<float>(cell);
        return std::lerp(points[first + from].height, points[first + from + cell].height, share);
    };
    constexpr auto kSkirt = LandMesh::kGridPoints;
    auto widest = 0.0F;
    for (auto along = 0.0F; along <= kSize; along += 0.25F) {
        for (std::size_t mine = 0; mine < LandMesh::kLevels; ++mine) {
            for (std::size_t other = 0; other < LandMesh::kLevels; ++other) {
                // The grid's first row lies along the same edge.
                EXPECT_LT(line_at(kSkirt, mine, along), line_at(0, other, along));
                widest = std::max(widest, line_at(0, mine, along) - line_at(0, other, along));
            }
        }
    }
    EXPECT_GT(widest, 0.1F) << "this land would show no cracks even without skirts";
}

TEST_F(LandMeshTest, LightChangesEvenlyAcrossEdges) {
    const auto west = LandMesh::points(*land_.find(kPiece), land_);
    const auto east = LandMesh::points(*land_.find(kEast), land_);
    const auto alone = LandMesh::points(*land_.find(kPiece), TerrainMap{});
    auto largest_difference = 0.0F;
    // Beside the first row may lie land that nobody knows.
    for (std::size_t z = 1; z < LandMesh::kPointsPerSide; ++z) {
        const auto& left = west[z * LandMesh::kPointsPerSide + LandMesh::kPointsPerSide - 1];
        const auto& right = east[z * LandMesh::kPointsPerSide];
        EXPECT_NEAR(left.rise_x, right.rise_x, 1e-3F);
        EXPECT_NEAR(left.rise_z, right.rise_z, 1e-3F);
        const auto& without = alone[z * LandMesh::kPointsPerSide + LandMesh::kPointsPerSide - 1];
        largest_difference = std::max(largest_difference, std::abs(without.rise_x - left.rise_x));
    }
    EXPECT_GT(largest_difference, 0.01F);
}

TEST(LandMeshLevelTest, CoarserLevelsCostLess) {
    const auto finest = LandMesh::triangles(0);
    EXPECT_EQ(finest.size(), (128U * 128U * 2 + 4U * 128U * 2) * 3);
    EXPECT_EQ(LandMesh::triangles(2).size(), (32U * 32U * 2 + 4U * 32U * 2) * 3);
    EXPECT_LT(*std::ranges::max_element(finest), LandMesh::kPoints);
}

}  // namespace
}  // namespace vw::client
