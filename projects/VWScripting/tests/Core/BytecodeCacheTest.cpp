#include <VWScripting/Core/BytecodeCache.hpp>

#include <gtest/gtest.h>

namespace vw::scripting {
namespace {

TEST(BytecodeCacheTest, CompilesValidLuauAndDeduplicatesByContentHash) {
    BytecodeCache cache;
    const auto first = cache.compile("local x = 1 + 2\nreturn x");
    ASSERT_TRUE(std::holds_alternative<std::shared_ptr<const BytecodeCache::Compiled>>(first));
    const auto second = cache.compile("local x = 1 + 2\nreturn x");
    ASSERT_TRUE(std::holds_alternative<std::shared_ptr<const BytecodeCache::Compiled>>(second));
    EXPECT_EQ(std::get<0>(first).get(), std::get<0>(second).get());
    EXPECT_EQ(cache.size(), 1U);

    const auto other = cache.compile("local y = 3\nreturn y");
    ASSERT_TRUE(std::holds_alternative<std::shared_ptr<const BytecodeCache::Compiled>>(other));
    EXPECT_EQ(cache.size(), 2U);
}

TEST(BytecodeCacheTest, ReportsSyntaxErrorWithLineNumber) {
    BytecodeCache cache;
    const auto result = cache.compile("local a = 1\nlocal b = (\n");
    ASSERT_TRUE(std::holds_alternative<ScriptError>(result));
    const auto& err = std::get<ScriptError>(result);
    EXPECT_GE(err.line, 2);
    EXPECT_FALSE(err.message.empty());
    EXPECT_EQ(cache.size(), 0U);
}

}  // namespace
}  // namespace vw::scripting
