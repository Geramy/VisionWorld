#include <VWClientCore/Names/DisplayName.hpp>

#include <VWShared/Packets/Session/VWHelloPacket.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

constexpr auto kMost = packets::VWHelloPacket::kMaxNameBytes;

TEST(DisplayNameTest, KeepsAnOrdinaryName) {
    EXPECT_EQ(DisplayName::from("Ada Lovelace"), "Ada Lovelace");
    EXPECT_EQ(DisplayName::from("Zoë"), "Zoë");
}

TEST(DisplayNameTest, TidiesSpacesAndLineBreaks) {
    EXPECT_EQ(DisplayName::from("  Ada \n\t Lovelace "), "Ada Lovelace");
}

TEST(DisplayNameTest, NobodyIsNameless) {
    EXPECT_EQ(DisplayName::from(""), DisplayName::kNobody);
    EXPECT_EQ(DisplayName::from(" \n "), DisplayName::kNobody);
}

TEST(DisplayNameTest, CutsLongNamesBetweenCharacters) {
    EXPECT_EQ(DisplayName::from(std::string(kMost + 9, 'a')), std::string(kMost, 'a'));

    // The last character has two bytes, and only one would fit.
    const std::string almost(kMost - 1, 'a');
    EXPECT_EQ(DisplayName::from(almost + "ë"), almost);
    EXPECT_EQ(DisplayName::from(std::string(kMost - 2, 'a') + "ë"), std::string(kMost - 2, 'a') + "ë");
}

}  // namespace
}  // namespace vw::client
