#include <VWShared/Packets/Session/VWPersonProofPacket.hpp>

#include <gtest/gtest.h>

#include <numeric>

namespace vw::packets {
namespace {

TEST(VWPersonProofPacketTest, SurvivesTheTrip) {
    PersonProof proof;
    std::iota(proof.person.bytes.begin(), proof.person.bytes.end(), std::uint8_t{1});
    std::iota(proof.signature.begin(), proof.signature.end(), std::uint8_t{100});
    const auto frame = VWPersonProofPacket{proof}.to_frame();
    EXPECT_EQ(frame.size(), 1U + 32U + 64U);
    const auto parsed = VWPersonProofPacket::parse(ByteView{frame}.subspan(1));
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->proof(), proof);
}

TEST(VWPersonProofPacketTest, RefusesAnyOtherLength) {
    auto frame = VWPersonProofPacket{PersonProof{}}.to_frame();
    EXPECT_FALSE(VWPersonProofPacket::parse(ByteView{frame}.subspan(2)));
    frame.emplace_back();
    EXPECT_FALSE(VWPersonProofPacket::parse(ByteView{frame}.subspan(1)));
}

}  // namespace
}  // namespace vw::packets
