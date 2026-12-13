#include <VWClientCore/Scene/MemoryParts.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

constexpr auto kStep = MemoryParts::kStep;

TEST(MemoryPartsTest, PartsLieBehindEachOther) {
    MemoryParts parts{4 * kStep};
    EXPECT_EQ(parts.take(1), 0U);
    EXPECT_EQ(parts.take(kStep), kStep);
    EXPECT_EQ(parts.take(kStep + 1), 2 * kStep);
}

TEST(MemoryPartsTest, FillsUpToTheLastByte) {
    MemoryParts parts{3 * kStep - 1};
    EXPECT_EQ(parts.take(2 * kStep), 0U);
    EXPECT_EQ(parts.take(kStep), std::nullopt);
    EXPECT_EQ(parts.take(kStep - 1), 2 * kStep);
    EXPECT_EQ(parts.take(1), std::nullopt);
}

TEST(MemoryPartsTest, StartsAgainWhenAllIsFree) {
    MemoryParts parts{kStep};
    EXPECT_TRUE(parts.take(kStep));
    parts.free_all();
    EXPECT_EQ(parts.take(kStep), 0U);
}

TEST(MemoryPartsTest, NothingFitsIntoNothing) {
    EXPECT_EQ(MemoryParts{}.take(1), std::nullopt);
    EXPECT_EQ(MemoryParts{kStep}.take(static_cast<std::size_t>(-1)), std::nullopt);
}

}  // namespace
}  // namespace vw::client
