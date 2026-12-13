#include <VWServer/Chat/KeyedHash.hpp>

#include <gtest/gtest.h>

namespace vw::server {
namespace {

/// The example of the authors: the key 00 01 ... 0f, and messages of 00 01 02 and so on.
TEST(KeyedHashTest, GivesWhatTheAuthorsGive) {
    const KeyedHash::Key key{.low = 0x0706'0504'0302'0100, .high = 0x0F0E'0D0C'0B0A'0908};
    ByteBuffer bytes;
    EXPECT_EQ(KeyedHash::of(bytes, key),
              (chat::Seal{.high = 0x9302'55C7'1472'F66D, .low = 0xE6A8'25BA'047F'81A3}));
    bytes.push_back(std::byte{0});
    EXPECT_EQ(KeyedHash::of(bytes, key),
              (chat::Seal{.high = 0x45FC'229B'1159'7634, .low = 0x44AF'996B'D8C1'87DA}));
}

TEST(KeyedHashTest, EveryByteCounts) {
    const auto key = KeyedHash::Key::random();
    ByteBuffer bytes(21);
    const auto before = KeyedHash::of(bytes, key);
    for (auto& byte : bytes) {
        byte = std::byte{1};
        EXPECT_NE(KeyedHash::of(bytes, key), before);
        byte = std::byte{0};
    }
    bytes.push_back(std::byte{0});
    EXPECT_NE(KeyedHash::of(bytes, key), before);
}

}  // namespace
}  // namespace vw::server
