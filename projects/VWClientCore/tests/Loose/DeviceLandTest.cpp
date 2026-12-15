#include <VWClientCore/Loose/DeviceLand.hpp>

#include <VWShared/Globe/PieceId.hpp>
#include <VWShared/Terrain/TerrainChunk.hpp>
#include <VWShared/Terrain/TerrainMap.hpp>

#include <gtest/gtest.h>

#include <array>
#include <memory>
#include <span>
#include <vector>

namespace vw::client {
namespace {

constexpr globe::PieceId kPiece{.patch = 1, .level = globe::PieceId::kFinest};
constexpr globe::PieceId kOther{.patch = 2, .level = globe::PieceId::kFinest};

using Heights = std::span<float, physics::GroundWindow::kCorners>;

/// A chunk whose every corner is `metres` above the sea.
std::shared_ptr<const TerrainChunk> flat_at(float metres) {
    std::vector<std::int32_t> heights(TerrainChunk::kSampleCount,
                                      static_cast<std::int32_t>(metres * 100.0F));
    return std::make_shared<const TerrainChunk>(kPiece, 1, std::move(heights));
}

TEST(DeviceLandTest, SaysUnknownWhereThereIsNoLand) {
    const TerrainMap empty;
    DeviceLand land{&empty};
    const physics::GroundWindow window{.piece = kPiece};
    std::array<float, physics::GroundWindow::kCorners> out{};
    EXPECT_FALSE(land.heights(window, out));
}

TEST(DeviceLandTest, ReadsTheHeightsOfThePieceItIsAskedFor) {
    TerrainMap land;
    land.put(flat_at(2.5F));
    DeviceLand ground{&land};
    const physics::GroundWindow window{.piece = kPiece, .column = 4, .row = 6};
    std::array<float, physics::GroundWindow::kCorners> out{-1.0F};
    ASSERT_TRUE(ground.heights(window, out));
    for (const float height : out) {
        EXPECT_FLOAT_EQ(height, 2.5F);
    }
}

TEST(DeviceLandTest, WaitsForALandThatHasNotArrived) {
    TerrainMap land;
    land.put(flat_at(1.0F));
    DeviceLand ground{&land};
    const physics::GroundWindow window{.piece = kOther};
    std::array<float, physics::GroundWindow::kCorners> out{-1.0F};
    EXPECT_FALSE(ground.heights(window, out));
}

}  // namespace
}  // namespace vw::client
