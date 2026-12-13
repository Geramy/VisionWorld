#include <VWShared/Text/LetterCase.hpp>

#include <gtest/gtest.h>

namespace vw {
namespace {

TEST(LetterCaseTest, MakesCapitalsSmall) {
    EXPECT_EQ(LetterCase::lowered("My House 2"), "my house 2");
    EXPECT_EQ(LetterCase::lowered("ÉCOLE ÅNGSTRÖM ×"), "école ångström ×");
    EXPECT_EQ(LetterCase::lowered("ŁÓDŹ ŽIŽKOV ŠKODA ŸĞ"), "łódź žižkov škoda ÿğ");
    EXPECT_EQ(LetterCase::lowered("ΑΘΗΝΑ"), "αθηνα");
    EXPECT_EQ(LetterCase::lowered("МОСКВА Ёлка"), "москва ёлка");
}

TEST(LetterCaseTest, LeavesTheRestAsItIs) {
    for (const auto* text : {"", "東京", "already small", "ßþ÷"}) {
        EXPECT_EQ(LetterCase::lowered(text), text);
    }
}

}  // namespace
}  // namespace vw
