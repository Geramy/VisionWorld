#include <VWShared/Packets/Transport/VWWorldProofPacket.hpp>
#include <VWShared/Packets/Transport/VWWorldQuestionPacket.hpp>

#include <gtest/gtest.h>

#include <numeric>

namespace vw::packets {
namespace {

WorldProof proof_with(std::size_t certificate_bytes) {
    WorldProof proof;
    std::iota(proof.signature.begin(), proof.signature.end(), std::uint8_t{100});
    proof.certificate.assign(certificate_bytes, 'c');
    proof.protocol = 70'000;
    return proof;
}

std::optional<VWWorldProofPacket> round_trip(const WorldProof& proof) {
    const auto frame = VWWorldProofPacket{proof}.to_frame();
    return VWWorldProofPacket::parse(ByteView{frame}.subspan(1));
}

TEST(WorldProofPacketsTest, CarryTheQuestion) {
    WorldQuestion question;
    std::iota(question.begin(), question.end(), std::uint8_t{1});
    auto frame = VWWorldQuestionPacket{question}.to_frame();
    const auto parsed = VWWorldQuestionPacket::parse(ByteView{frame}.subspan(1));
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->question(), question);
    EXPECT_FALSE(VWWorldQuestionPacket::parse(ByteView{frame}.subspan(2)));
    frame.emplace_back();
    EXPECT_FALSE(VWWorldQuestionPacket::parse(ByteView{frame}.subspan(1)));
}

TEST(WorldProofPacketsTest, CarryTheProof) {
    const auto proof = proof_with(290);
    const auto parsed = round_trip(proof);
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->proof(), proof);
}

TEST(WorldProofPacketsTest, LimitTheCertificate) {
    EXPECT_FALSE(round_trip(proof_with(0)));
    EXPECT_TRUE(round_trip(proof_with(WorldProof::kMaxCertificateBytes)));
    EXPECT_FALSE(round_trip(proof_with(WorldProof::kMaxCertificateBytes + 1)));
}

TEST(WorldProofPacketsTest, SurviveTruncatedAndCorruptedBytes) {
    const auto frame = VWWorldProofPacket{proof_with(40)}.to_frame();
    const auto payload = ByteView{frame}.subspan(1);
    for (std::size_t size = 0; size < payload.size(); ++size) {
        static_cast<void>(VWWorldProofPacket::parse(payload.first(size)));
    }
    for (std::size_t i = 0; i < payload.size(); ++i) {
        for (int value = 0; value < 256; ++value) {
            ByteBuffer damaged{payload.begin(), payload.end()};
            damaged[i] = static_cast<std::byte>(value);
            if (const auto parsed = VWWorldProofPacket::parse(damaged)) {
                EXPECT_LE(parsed->proof().certificate.size(), WorldProof::kMaxCertificateBytes);
            }
        }
    }
    EXPECT_FALSE(VWWorldProofPacket::parse({}));
}

}  // namespace
}  // namespace vw::packets
