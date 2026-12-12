#include <VWShared/Text/Utf8.hpp>

#include <gtest/gtest.h>

namespace vw {
namespace {

TEST(Utf8Test, WritesWhatItReads) {
    for (const std::uint32_t character : {0x01U, 0x41U, 0x7FU, 0x80U, 0x7FFU, 0x800U, 0xD7FFU, 0xE000U,
                                          0xFFFFU, 0x1'0000U, 0x1'F3D9U, 0x10'FFFFU}) {
        std::string text;
        Utf8::append(text, character);
        text += '!';
        std::string_view rest = text;
        EXPECT_EQ(Utf8::take(rest), character);
        EXPECT_EQ(rest, "!");
    }
}

TEST(Utf8Test, TakesNothingThatIsNotWellFormed) {
    using namespace std::string_view_literals;
    for (const auto text : {"\0"sv, "\x80"sv, "\xC3"sv, "\xC3("sv, "\xC0\x80"sv, "\xE0\x80\xAF"sv,
                            "\xED\xA0\x80"sv, "\xF4\x90\x80\x80"sv, "\xF8\x88\x80\x80\x80"sv, "\xFF"sv}) {
        auto rest = text;
        EXPECT_EQ(Utf8::take(rest), 0U) << testing::PrintToString(text);
        EXPECT_EQ(rest, text);
    }
}

}  // namespace
}  // namespace vw
