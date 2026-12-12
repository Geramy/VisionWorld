#include <VWShared/Terrain/HeightCodec.hpp>

#include <VWShared/Packets/Core/FrameLimits.hpp>
#include <VWShared/Terrain/TerrainChunk.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <random>

namespace vw {
namespace {

constexpr auto kHighest = TerrainChunk::kMaxHeightCentimetres;

template <typename Height>
std::vector<std::int32_t> land(Height&& height) {
    std::vector<std::int32_t> heights;
    for (std::size_t index = 0; index < TerrainChunk::kSampleCount; ++index) {
        heights.push_back(height(index % TerrainChunk::kSamplesPerSide,
                                 index / TerrainChunk::kSamplesPerSide));
    }
    return heights;
}

TEST(HeightCodecTest, SmoothLandIsSmallAndUnchanged) {
    const auto hills = land([](std::size_t x, std::size_t z) {
        return static_cast<std::int32_t>(2'000.0 * std::sin(static_cast<double>(x) / 20.0) *
                                         std::cos(static_cast<double>(z) / 30.0));
    });
    const auto packed = HeightCodec::pack(hills);
    EXPECT_LT(packed.size(), 8'000U);
    EXPECT_EQ(HeightCodec::unpack(packed), hills);
}

TEST(HeightCodecTest, TheWorstLandStillFitsAFrame) {
    std::mt19937 random{3};
    const auto noise = land([&](std::size_t, std::size_t) {
        return std::uniform_int_distribution{-kHighest, kHighest}(random);
    });
    const auto spikes = land([](std::size_t x, std::size_t z) {
        return (x + z) % 2 == 0 ? kHighest : -kHighest;
    });
    for (const auto& heights : {noise, spikes}) {
        const auto packed = HeightCodec::pack(heights);
        EXPECT_LT(packed.size() + 100, packets::kMaxReliableFrameBytes);
        EXPECT_EQ(HeightCodec::unpack(packed), heights);
    }
}

TEST(HeightCodecTest, RejectsAnythingButOneWholeChunk) {
    auto packed = HeightCodec::pack(land([](std::size_t x, std::size_t) {
        return static_cast<std::int32_t>(x * x);
    }));
    for (std::size_t size = 0; size < packed.size(); size += 97) {
        EXPECT_FALSE(HeightCodec::unpack(ByteView{packed}.first(size)));
    }
    packed.push_back(std::byte{0});
    EXPECT_FALSE(HeightCodec::unpack(packed));
    EXPECT_FALSE(HeightCodec::unpack(ByteBuffer(60'000, std::byte{0xFF})));
}

TEST(HeightCodecTest, SurvivesRandomBytes) {
    std::mt19937 random{5};
    for (int attempt = 0; attempt < 300; ++attempt) {
        ByteBuffer bytes(20'000);
        for (auto& byte : bytes) {
            byte = static_cast<std::byte>(random());
        }
        // A small k in front lets the reader get further.
        bytes.front() = static_cast<std::byte>(attempt % 32);
        if (const auto heights = HeightCodec::unpack(bytes)) {
            EXPECT_EQ(heights->size(), TerrainChunk::kSampleCount);
        }
    }
}

}  // namespace
}  // namespace vw
