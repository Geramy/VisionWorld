#include <VWClientCore/Timing/LastUse.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using namespace std::chrono_literals;

constexpr TimePoint kStart{};

TEST(LastUseTest, NobodyNeedsItBeforeItsFirstUse) {
    EXPECT_FALSE(LastUse{}.is_recent(kStart));
    EXPECT_FALSE(LastUse{}.is_recent(kStart + 24h));
}

TEST(LastUseTest, StaysForAWhile) {
    LastUse use;
    use.use(kStart);
    EXPECT_TRUE(use.is_recent(kStart));
    EXPECT_TRUE(use.is_recent(kStart + LastUse::kKept - 1ms));
    EXPECT_FALSE(use.is_recent(kStart + LastUse::kKept));
}

TEST(LastUseTest, EachUseKeepsItLonger) {
    LastUse use;
    use.use(kStart);
    use.use(kStart + 1min);
    EXPECT_TRUE(use.is_recent(kStart + LastUse::kKept + 59s));
    EXPECT_FALSE(use.is_recent(kStart + LastUse::kKept + 1min));
}

}  // namespace
}  // namespace vw::client
