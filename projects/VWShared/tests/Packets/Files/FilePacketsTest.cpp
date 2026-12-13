#include <VWShared/Packets/Files/VWFileAnswerPacket.hpp>
#include <VWShared/Packets/Files/VWFileOfferPacket.hpp>
#include <VWShared/Packets/Files/VWFilePiecePacket.hpp>
#include <VWShared/Packets/Files/VWFileQuestionPacket.hpp>

#include <gtest/gtest.h>

namespace vw::packets {
namespace {

using files::FileKind;
using files::FileState;

const auto kFile = [] {
    ByteBuffer file(VWFilePiecePacket::kMaxBytes + 10);
    for (std::size_t i = 0; i < file.size(); ++i) {
        file[i] = static_cast<std::byte>(i % 251);
    }
    return file;
}();
const auto kHash = Sha256::of(kFile);

template <typename Packet>
std::optional<Packet> sent(const Packet& packet) {
    const auto frame = packet.to_frame();
    return Packet::parse(ByteView{frame}.subspan(1));
}

TEST(FilePacketsTest, OfferAnswerAndQuestionSurviveTheTrip) {
    const auto offer = sent(VWFileOfferPacket{kHash, 77, FileKind::Page});
    ASSERT_TRUE(offer);
    EXPECT_EQ(offer->hash(), kHash);
    EXPECT_EQ(offer->size(), 77U);
    EXPECT_EQ(offer->kind(), FileKind::Page);
    const auto answer = sent(VWFileAnswerPacket{kHash, FileState::Wanted, 5});
    ASSERT_TRUE(answer);
    EXPECT_EQ(answer->hash(), kHash);
    EXPECT_EQ(answer->state(), FileState::Wanted);
    EXPECT_EQ(answer->from(), 5U);
    const auto question = sent(VWFileQuestionPacket{kHash, 9});
    ASSERT_TRUE(question);
    EXPECT_EQ(question->hash(), kHash);
    EXPECT_EQ(question->from(), 9U);
}

TEST(FilePacketsTest, NobodyMakesUpNewKinds) {
    EXPECT_FALSE(sent(VWFileOfferPacket{kHash, 77, static_cast<FileKind>(2)}));
    EXPECT_FALSE(sent(VWFileAnswerPacket{kHash, static_cast<FileState>(9)}));
}

TEST(FilePacketsTest, PiecesMakeTheWholeFile) {
    ByteBuffer arrived;
    while (arrived.size() < kFile.size()) {
        const auto piece =
            sent(VWFilePiecePacket::of(kHash, kFile, static_cast<std::uint32_t>(arrived.size())));
        ASSERT_TRUE(piece);
        EXPECT_EQ(piece->hash(), kHash);
        EXPECT_EQ(piece->from(), arrived.size());
        arrived.insert(arrived.end(), piece->bytes().begin(), piece->bytes().end());
    }
    EXPECT_EQ(arrived, kFile);
}

TEST(FilePacketsTest, APieceHasSomethingButNotTooMuch) {
    EXPECT_FALSE(sent(VWFilePiecePacket{kHash, 0, {}}));
    EXPECT_FALSE(sent(VWFilePiecePacket{kHash, 0, ByteBuffer(VWFilePiecePacket::kMaxBytes + 1)}));
    EXPECT_FALSE(sent(VWFilePiecePacket::of(kHash, kFile, 1'000'000)));
}

}  // namespace
}  // namespace vw::packets
