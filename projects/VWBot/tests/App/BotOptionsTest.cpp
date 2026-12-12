#include <VWBot/App/BotOptions.hpp>

#include <gtest/gtest.h>

#include <array>

namespace vw::bot {
namespace {

template <std::size_t kCount>
BotOptions options_from(const std::array<const char*, kCount>& arguments) {
    return BotOptions::from({arguments, {"count", "people"}});
}

TEST(BotOptionsTest, BotsAreGuestsWithNumbers) {
    const auto options = options_from<2>({"--count", "3"});
    EXPECT_EQ(options.count, 3U);
    EXPECT_EQ(options.name_of(0), "Bot 1");
    EXPECT_EQ(options.person_of(0), "");
}

TEST(BotOptionsTest, EveryNameIsAPersonOfItsOwn) {
    const auto options = options_from<2>({"--people", "Grace,Alan Turing,Katherine"});
    EXPECT_EQ(options.count, 3U);
    EXPECT_EQ(options.name_of(1), "Alan Turing");
    EXPECT_EQ(options.person_of(1), "Alan Turing");
}

TEST(BotOptionsTest, FurtherBotsAreGuests) {
    const auto options = options_from<4>({"--people", "Grace", "--count", "2"});
    EXPECT_EQ(options.count, 2U);
    EXPECT_EQ(options.person_of(0), "Grace");
    EXPECT_EQ(options.name_of(1), "Bot 2");
    EXPECT_EQ(options.person_of(1), "");
}

}  // namespace
}  // namespace vw::bot
