#include <VWShared/Terrain/WaterCodec.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <random>

namespace vw {
namespace {

constexpr std::size_t kSide = 33;

/// A river that falls to the south and winds a little.
WaterSheet river() {
    std::vector<std::int32_t> levels;
    for (std::size_t i = 0; i < kSide * kSide; ++i) {
        const auto z = static_cast<double>(i / kSide);
        const auto away = std::abs(static_cast<double>(i % kSide) - 16.0 - 5.0 * std::sin(z / 6.0));
        levels.push_back(away < 4.0 ? 3'000 - 7 * static_cast<std::int32_t>(z) : WaterSheet::kNone);
    }
    return {kSide, std::move(levels)};
}

WaterSheet flat(std::int32_t level) {
    return {kSide, std::vector<std::int32_t>(kSide * kSide, level)};
}

bool is_same(const std::optional<WaterSheet>& a, const WaterSheet& b) {
    return a && std::ranges::equal(a->levels(), b.levels());
}

TEST(WaterCodecTest, KeepsEveryLevelInFewBytes) {
    const auto packed = WaterCodec::pack(river());
    EXPECT_LT(packed.size(), 300U);
    EXPECT_TRUE(is_same(WaterCodec::unpack(packed, kSide), river()));
    for (const auto level : {WaterSheet::kNone, -1'500'000, 0, 1'500'000}) {
        EXPECT_TRUE(is_same(WaterCodec::unpack(WaterCodec::pack(flat(level)), kSide), flat(level)));
    }
}

TEST(WaterCodecTest, RejectsAnythingButOneWholeSheet) {
    auto packed = WaterCodec::pack(river());
    EXPECT_FALSE(WaterCodec::unpack(packed, kSide + 1));
    for (std::size_t size = 0; size < packed.size(); ++size) {
        EXPECT_FALSE(WaterCodec::unpack(ByteView{packed}.first(size), kSide)) << size;
    }
    packed.push_back(std::byte{0});
    EXPECT_FALSE(WaterCodec::unpack(packed, kSide));
}

TEST(WaterCodecTest, SurvivesRandomBytes) {
    std::mt19937 random{5};
    for (int attempt = 0; attempt < 3'000; ++attempt) {
        ByteBuffer bytes(400);
        for (auto& byte : bytes) {
            byte = static_cast<std::byte>(random());
        }
        bytes.front() = static_cast<std::byte>(attempt % 32);
        if (const auto water = WaterCodec::unpack(bytes, kSide)) {
            EXPECT_EQ(water->levels().size(), kSide * kSide);
        }
    }
}

TEST(WaterSheetTest, HasALevelOnlyBetweenFourLevels) {
    std::vector<std::int32_t> levels(kSide * kSide, WaterSheet::kNone);
    levels[0] = levels[1] = 100;
    levels[kSide] = levels[kSide + 1] = 200;
    const WaterSheet water{kSide, levels};
    EXPECT_EQ(water.level_at(0.5F, 0.5F), 150.0F);
    EXPECT_EQ(water.level_at(0.0F, 1.0F), std::nullopt);
    EXPECT_EQ(water.level_at(1.5F, 0.5F), std::nullopt);
    EXPECT_EQ(water.level_at(32.0F, 32.0F), std::nullopt);
}

}  // namespace
}  // namespace vw
