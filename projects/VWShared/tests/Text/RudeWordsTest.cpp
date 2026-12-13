#include <VWShared/Text/RudeWords.hpp>

#include <gtest/gtest.h>

namespace vw {
namespace {

TEST(RudeWordsTest, OrdinaryTextStaysAsItIs) {
    for (const auto* text :
         {"", "Hello, how are you?", "The assassin from Scunthorpe has a class at seven.",
          "Bitte gib mir den Schlüssel", "It costs $50 or 20% less!", "I am gay, and she is a Muslim.",
          "What the hell", "See you tomorrow xxx", "* * *",
          "\xE6\x9D\xB1\xE4\xBA\xAC \xF0\x9F\x8F\x99"}) {
        EXPECT_EQ(RudeWords::covered(text), text);
    }
}

TEST(RudeWordsTest, CoversTheWordAndNothingElse) {
    EXPECT_EQ(RudeWords::covered("You bitch!"), "You •••••!");
    EXPECT_EQ(RudeWords::covered("BITCH, go"), "•••••, go");
    EXPECT_EQ(RudeWords::covered("two bastards here"), "two •••••••• here");
}

TEST(RudeWordsTest, KnowsTheUsualTricks) {
    for (const auto* text : {"b1tch", "b*tch", "biiiitch", "b i t c h", "B.I.T.C.H", "b!+ bitch"}) {
        EXPECT_NE(RudeWords::covered(text), text) << text;
    }
}

TEST(RudeWordsTest, NamesMayNotHaveStrongWords) {
    for (const auto* name : {"Ann", "Ann's City", "Dick Whittington", "Essex", "Scunthorpe", "Zoë",
                             "Cassandra", "Bob_the_builder", "Analyst", "Virginia"}) {
        EXPECT_FALSE(RudeWords::are_in_name(name)) << name;
    }
    for (const auto* name : {"bitch", "BigBitch", "big_bitch", "The B1tch", "bitches"}) {
        EXPECT_TRUE(RudeWords::are_in_name(name)) << name;
    }
}

TEST(RudeWordsTest, LongNonsenseIsNoProblem) {
    const std::string stars(500, '*');
    EXPECT_EQ(RudeWords::covered(stars), stars);
    std::string letters;
    for (int i = 0; i < 250; ++i) {
        letters += "x ";
    }
    EXPECT_EQ(RudeWords::covered(letters), letters);
}

}  // namespace
}  // namespace vw
