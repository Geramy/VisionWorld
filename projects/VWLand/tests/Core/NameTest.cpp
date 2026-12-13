#include <VWLand/Core/Name.hpp>

#include <gtest/gtest.h>

#include <string>

namespace vw::land {
namespace {

TEST(NameTest, TakesEveryLanguage) {
    EXPECT_TRUE(is_name("Ann's City"));
    EXPECT_TRUE(is_name("\xC3\x89toile \xE6\x9D\xB1\xE4\xBA\xAC \xF0\x9F\x8F\x99"));
    EXPECT_TRUE(is_name(std::string(64, 'a')));
    EXPECT_FALSE(is_name(std::string(65, 'a')));
    EXPECT_FALSE(is_name(""));
}

TEST(NameTest, RefusesWhatADatabaseWouldNotTake) {
    using namespace std::string_view_literals;
    for (const auto text : {"a\0b"sv, "a\nb"sv, "\x7F"sv, "\xC2\x85"sv, "\x80"sv, "\xC3"sv, "\xC3("sv,
                            "\xC0\x80"sv, "\xE0\x80\xAF"sv, "\xED\xA0\x80"sv, "\xF4\x90\x80\x80"sv,
                            "\xF8\x88\x80\x80\x80"sv, "\xFF"sv}) {
        EXPECT_FALSE(is_name(text)) << testing::PrintToString(text);
    }
}

TEST(NameTest, RefusesWhatWouldChangeTheTextAroundIt) {
    EXPECT_FALSE(is_name("Ann\u202E"));
    EXPECT_FALSE(is_name("\u3164"));
    EXPECT_FALSE(is_name(" Ann"));
    EXPECT_FALSE(is_name("Bitch City"));
}

}  // namespace
}  // namespace vw::land
