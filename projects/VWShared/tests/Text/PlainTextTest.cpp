#include <VWShared/Text/PlainText.hpp>
#include <VWShared/Text/Utf8.hpp>

#include <gtest/gtest.h>

#include <random>

namespace vw {
namespace {

using Lines = PlainText::Lines;

std::string line(std::string_view text) { return PlainText::from(text, Lines::One); }

TEST(PlainTextTest, KeepsEveryLanguageAndEmoji) {
    for (const std::string text :
         {"Ann's City", "Étoile 東京 \U0001F3D9", "مرحبا שלום",
          "ết Việt", "ที่นี่", "क्‍ष",
          "\U0001F469\U0001F3FD‍\U0001F680 ❤️ \U0001F1E9\U0001F1EA"}) {
        EXPECT_EQ(line(text), text);
    }
}

TEST(PlainTextTest, LeavesOutWhatTurnsOrHidesText) {
    EXPECT_EQ(line("a\u202Eb\u2066c\u2069d\u200Fe؜f"), "abcdef");
    EXPECT_EQ(line("a\u200Bb\uFEFFc­d⁠e\x07" "f"), "abcdef");
    EXPECT_EQ(line("\U0001F3F4\U000E0067\U000E007F"), "\U0001F3F4") << "tags can hide words";
    EXPECT_EQ(line("ㅤ⠀ ‍"), "") << "a name that nobody sees";
    EXPECT_EQ(line("a\xFF\xC3" "b"), "ab");
}

TEST(PlainTextTest, KeepsMarksFromPilingUp) {
    std::string pile = "a";
    for (int i = 0; i < 100; ++i) {
        pile += "́";
    }
    EXPECT_EQ(line(pile + "b"), "á́́́b");
    EXPECT_EQ(line("́a"), "a") << "it would hang on the name before the text";
}

TEST(PlainTextTest, KeepsSpacesAndLinesInBounds) {
    EXPECT_EQ(line("  a \t　 b\r\nc  "), "a b c");
    EXPECT_EQ(PlainText::from("\na\r\nb\n\n\n\n\nc d \n ", Lines::Many), "a\nb\n\nc\nd");
}

TEST(PlainTextTest, CutsBetweenCharacters) {
    EXPECT_EQ(PlainText::shortened("aéé", Lines::One, 4), "aé");
    EXPECT_EQ(PlainText::shortened("a b", Lines::One, 2), "a") << "no space at the end";
    EXPECT_EQ(PlainText::length_of("aé\U0001F3D9"), 3U);
}

TEST(PlainTextTest, LeavesSpacesToWhoeverIsStillTyping) {
    EXPECT_EQ(PlainText::while_typing("well  \n\n\n", Lines::Many, 100), "well  \n\n\n");
    EXPECT_EQ(PlainText::while_typing("one\r\ntwo\n", Lines::One, 100), "one two ");
    EXPECT_EQ(PlainText::while_typing("a\u202Eb\x07\xFF" "c", Lines::Many, 100), "abc");
    EXPECT_EQ(PlainText::while_typing("", Lines::One, 0), "");
    EXPECT_FALSE(PlainText::while_typing("abcd", Lines::One, 3));
}

TEST(PlainTextTest, AnyBytesComeOutWellFormedAndStaySo) {
    std::mt19937 random{7};
    for (int round = 0; round < 20'000; ++round) {
        std::string bytes(random() % 24, '\0');
        for (auto& byte : bytes) {
            byte = static_cast<char>(random() % 4 == 0 ? 0xE2 : random());
        }
        for (const auto lines : {Lines::One, Lines::Many}) {
            const auto clean = PlainText::from(bytes, lines);
            for (std::string_view rest = clean; !rest.empty();) {
                ASSERT_NE(Utf8::take(rest), 0U);
            }
            ASSERT_EQ(PlainText::from(clean, lines), clean);
        }
    }
}

}  // namespace
}  // namespace vw
