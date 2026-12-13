#include <VWShared/Packets/Terrain/VWTerrainChunkPacket.hpp>

#include <VWSchemas/terrain/TerrainChunk_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>
#include <VWShared/Packets/Terrain/PieceWire.hpp>
#include <VWShared/Packets/Terrain/VWTerrainGonePacket.hpp>
#include <VWShared/Terrain/HeightCodec.hpp>

#include <gtest/gtest.h>

#include <algorithm>

namespace vw::packets {
namespace {

/// The last one of a row, where the next lies on another part of the planet.
constexpr globe::PieceId kPiece{.patch = 4,
                                .level = globe::PieceId::kFinest,
                                .column = (1U << globe::PieceId::kFinest) - 1,
                                .row = 77};

std::vector<std::int32_t> some_heights() {
    std::vector<std::int32_t> heights(TerrainChunk::kSampleCount);
    for (std::size_t index = 0; index < heights.size(); ++index) {
        heights[index] = static_cast<std::int32_t>(index % 300);
    }
    return heights;
}

std::optional<VWTerrainChunkPacket> parse(const globe::PieceId& piece, const ByteBuffer& packed) {
    flatbuffers::FlatBufferBuilder builder;
    const auto heights = builder.CreateVector(reinterpret_cast<const std::uint8_t*>(packed.data()),
                                              packed.size());
    const auto id = PieceWire::write(piece);
    ByteBuffer payload;
    TablePayload<wire::TerrainChunk>::append(
        builder, wire::CreateTerrainChunk(builder, &id, 1, heights), payload);
    return VWTerrainChunkPacket::parse(payload);
}

TEST(VWTerrainChunkPacketTest, KeepsEveryHeight) {
    const VWTerrainChunkPacket packet{
        std::make_shared<const TerrainChunk>(kPiece, 3, some_heights())};
    const auto frame = packet.to_frame();
    const auto parsed = VWTerrainChunkPacket::parse(ByteView{frame}.subspan(1));
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->chunk()->id(), kPiece);
    EXPECT_EQ(parsed->chunk()->version(), 3U);
    EXPECT_TRUE(std::ranges::equal(parsed->chunk()->heights(), some_heights()));
    EXPECT_EQ(parsed->to_frame(), frame);
}

TEST(VWTerrainChunkPacketTest, RejectsBrokenLand) {
    const auto packed = HeightCodec::pack(some_heights());
    EXPECT_TRUE(parse(kPiece, packed));
    EXPECT_FALSE(parse({.patch = 6, .level = globe::PieceId::kFinest}, packed));
    EXPECT_FALSE(parse(kPiece, {}));
    EXPECT_FALSE(parse(kPiece, {packed.begin(), packed.end() - 1}));

    const auto frame = VWTerrainChunkPacket{
        std::make_shared<const TerrainChunk>(kPiece, 1, some_heights())}.to_frame();
    for (std::size_t size = 0; size < 60; ++size) {
        EXPECT_FALSE(VWTerrainChunkPacket::parse(ByteView{frame}.subspan(1, size))) << size;
    }
}

TEST(VWTerrainChunkPacketTest, KeepsItsWater) {
    std::vector<std::int32_t> levels(
        TerrainChunk::kWaterSamplesPerSide * TerrainChunk::kWaterSamplesPerSide, WaterSheet::kNone);
    std::fill_n(levels.begin(), 3 * TerrainChunk::kWaterSamplesPerSide, 250);
    const VWTerrainChunkPacket packet{std::make_shared<const TerrainChunk>(
        kPiece, 1, some_heights(),
        std::make_shared<const WaterSheet>(TerrainChunk::kWaterSamplesPerSide, levels))};
    const auto frame = packet.to_frame();
    const auto parsed = VWTerrainChunkPacket::parse(ByteView{frame}.subspan(1));
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->chunk()->water_at(50.0F, 7.9F), 2.5F);
    EXPECT_EQ(parsed->chunk()->water_at(50.0F, 8.1F), std::nullopt);
    EXPECT_EQ(parsed->to_frame(), frame);
}

TEST(VWTerrainGonePacketTest, NamesOneChunkOfTheWorld) {
    const auto frame = VWTerrainGonePacket{kPiece}.to_frame();
    const auto payload = ByteView{frame}.subspan(1);
    ASSERT_TRUE(VWTerrainGonePacket::parse(payload));
    EXPECT_EQ(VWTerrainGonePacket::parse(payload)->chunk(), kPiece);
    EXPECT_FALSE(VWTerrainGonePacket::parse(payload.first(payload.size() - 1)));

    const auto beyond = VWTerrainGonePacket{{.level = globe::PieceId::kFinest, .row = 1U << globe::PieceId::kFinest}}.to_frame();
    EXPECT_FALSE(VWTerrainGonePacket::parse(ByteView{beyond}.subspan(1)));
}

}  // namespace
}  // namespace vw::packets
