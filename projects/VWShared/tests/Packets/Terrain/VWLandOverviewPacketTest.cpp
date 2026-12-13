#include <VWShared/Packets/Terrain/VWLandOverviewPacket.hpp>

#include <VWShared/Packets/Terrain/VWLandOverviewRequestPacket.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <limits>

namespace vw::packets {
namespace {

std::vector<std::int32_t> some_heights() {
    std::vector<std::int32_t> heights(TerrainChunk::kSampleCount);
    for (std::size_t index = 0; index < heights.size(); ++index) {
        heights[index] = static_cast<std::int32_t>(index % 170) - 80;
    }
    return heights;
}

TEST(VWLandOverviewPacketTest, KeepsEveryHeight) {
    const globe::PieceId id{.patch = 5, .level = OverviewTile::kFar, .column = 255, .row = 2};
    const VWLandOverviewPacket packet{std::make_shared<const OverviewTile>(id, 7, some_heights())};
    const auto frame = packet.to_frame();
    const auto parsed = VWLandOverviewPacket::parse(ByteView{frame}.subspan(1));
    ASSERT_TRUE(parsed && parsed->land());
    EXPECT_EQ(parsed->tile(), id);
    EXPECT_EQ(parsed->land()->version(), 7U);
    EXPECT_TRUE(std::ranges::equal(parsed->land()->heights(), some_heights()));
    EXPECT_EQ(parsed->to_frame(), frame);
}

TEST(VWLandOverviewPacketTest, CanSayThatThereIsNothingNew) {
    const globe::PieceId beyond{.patch = 9, .level = 99, .column = std::numeric_limits<std::uint32_t>::max(), .row = 0};
    const auto frame = VWLandOverviewPacket{beyond}.to_frame();
    const auto parsed = VWLandOverviewPacket::parse(ByteView{frame}.subspan(1));
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->tile(), beyond);
    EXPECT_FALSE(parsed->land());
    EXPECT_LT(frame.size(), 80U);
}

TEST(VWLandOverviewPacketTest, RejectsBrokenLand) {
    const VWLandOverviewPacket packet{std::make_shared<const OverviewTile>(
        globe::PieceId{.level = OverviewTile::kFar}, 1, std::vector<std::int32_t>(TerrainChunk::kSampleCount, 5))};
    const auto frame = packet.to_frame();
    const auto payload = ByteView{frame}.subspan(1);
    ASSERT_TRUE(VWLandOverviewPacket::parse(payload));
    // The last bytes may only fill up the length.
    for (std::size_t size = 0; size + 4 <= payload.size(); ++size) {
        EXPECT_FALSE(VWLandOverviewPacket::parse(payload.first(size))) << size;
    }
    const VWLandOverviewPacket nowhere{std::make_shared<const OverviewTile>(
        globe::PieceId{.level = OverviewTile::kFar, .column = 1U << OverviewTile::kFar}, 1, some_heights())};
    const auto bad_frame = nowhere.to_frame();
    EXPECT_FALSE(VWLandOverviewPacket::parse(ByteView{bad_frame}.subspan(1)));
}

TEST(VWLandOverviewRequestPacketTest, NamesATileAndTheKnownVersion) {
    const globe::PieceId id{.patch = 3, .level = OverviewTile::kNear, .column = 12, .row = 34};
    const auto frame = VWLandOverviewRequestPacket{id, 5}.to_frame();
    const auto payload = ByteView{frame}.subspan(1);
    const auto parsed = VWLandOverviewRequestPacket::parse(payload);
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->tile(), id);
    EXPECT_EQ(parsed->known_version(), 5U);
    EXPECT_FALSE(VWLandOverviewRequestPacket::parse(payload.first(payload.size() - 1)));
}

}  // namespace
}  // namespace vw::packets
