#include <VWClientCore/Files/FileErrand.hpp>
#include <VWClientCore/World/WorldVisit.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

#include <concepts>

namespace vw::client {
namespace {

using namespace packets;
using files::FileKind;
using files::FileState;

constexpr PeerId kServer{1000};
constexpr PeerId kAnnsHeadset{1};

FileLink::Content file(int content) {
    return std::make_shared<const ByteBuffer>(40'000, static_cast<std::byte>(content));
}

class FileErrandTest : public testing::Test {
protected:
    FileErrandTest() {
        server_.send(kAnnsHeadset, VWWelcomePacket{PlayerId{5}, 30, {0, 0, wire::Vec3{512, 0, 512}}, PersonId{1}});
    }

    void pass(int times = 1) {
        for (int i = 0; i < times; ++i) {
            static_cast<void>(visit_.receive());
            visit_.run(*errand_);
            server_.poll([&](PeerId, Channel channel, ByteView frame) {
                ServerDispatcher::dispatch(channel, frame, [&](const auto& packet) { hear(packet); });
            });
        }
    }
    void hear(const auto& packet) {
        using Packet = std::remove_cvref_t<decltype(packet)>;
        if constexpr (std::same_as<Packet, VWFileOfferPacket>) {
            offers_.push_back(packet);
        } else if constexpr (std::same_as<Packet, VWFilePiecePacket>) {
            arrived_.insert(arrived_.end(), packet.bytes().begin(), packet.bytes().end());
        } else if constexpr (std::same_as<Packet, VWFileQuestionPacket>) {
            questions_.push_back(packet);
        }
    }
    void send(const FileLink::Content& content) {
        link_.send({Sha256::of(*content), FileKind::Page, content});
    }
    void answer(const FileLink::Content& content, FileState state, std::uint32_t from = 0) {
        server_.send(kAnnsHeadset, VWFileAnswerPacket{Sha256::of(*content), state, from});
    }
    void give(const FileLink::Content& content) {
        for (std::size_t at = 0; at < content->size(); at += VWFilePiecePacket::kMaxBytes) {
            server_.send(kAnnsHeadset,
                         VWFilePiecePacket::of(Sha256::of(*content), *content, static_cast<std::uint32_t>(at)));
        }
    }

    net::LoopbackNetwork network_;
    net::LoopbackTransport server_ = network_.attach(kServer);
    net::LoopbackTransport client_ = network_.attach(kAnnsHeadset);
    std::uint32_t visits_ = 0;
    WorldVisit<net::LoopbackTransport> visit_{client_, kServer, visits_, "Ann"};
    FileLink link_;
    std::optional<FileErrand> errand_{std::in_place, link_};
    std::vector<VWFileOfferPacket> offers_;
    std::vector<VWFileQuestionPacket> questions_;
    ByteBuffer arrived_;
};

TEST_F(FileErrandTest, SendsOneFileAfterTheOther) {
    const auto wood = file(1);
    const auto stone = file(2);
    send(wood);
    send(stone);
    pass();
    ASSERT_EQ(offers_.size(), 1U);
    EXPECT_EQ(offers_[0].size(), wood->size());
    EXPECT_TRUE(arrived_.empty()) << "nobody wants it yet";
    answer(wood, FileState::Wanted);
    pass(3);
    EXPECT_EQ(arrived_, *wood);
    EXPECT_EQ(link_.progress_of(Sha256::of(*wood)).sent, wood->size());
    EXPECT_FALSE(link_.progress_of(Sha256::of(*wood)).end);
    answer(wood, FileState::Kept);
    pass(2);
    EXPECT_EQ(link_.progress_of(Sha256::of(*wood)).end, FileState::Kept);
    ASSERT_EQ(offers_.size(), 2U);
    answer(stone, FileState::TooMuch);
    pass();
    EXPECT_EQ(link_.progress_of(Sha256::of(*stone)).end, FileState::TooMuch);
}

TEST_F(FileErrandTest, OffersAgainInTheNextVisit) {
    const auto wood = file(1);
    send(wood);
    pass();
    answer(wood, FileState::Wanted);
    errand_.emplace(link_);
    pass(2);
    EXPECT_EQ(offers_.size(), 2U);
}

TEST_F(FileErrandTest, AForgottenFileStays) {
    const auto wood = file(1);
    send(wood);
    pass();
    link_.forget(Sha256::of(*wood));
    answer(wood, FileState::Wanted);
    pass(2);
    EXPECT_TRUE(arrived_.empty());
}

TEST_F(FileErrandTest, FetchesOneFileAfterTheOther) {
    const auto wood = file(1);
    const auto stone = file(2);
    for (const auto& one : {wood, stone, wood}) {
        link_.fetch({Sha256::of(*one), static_cast<std::uint32_t>(one->size())});
    }
    pass();
    ASSERT_EQ(questions_.size(), 1U);
    give(wood);
    pass();
    const auto fetched = link_.take_fetched();
    ASSERT_TRUE(fetched && fetched->content);
    EXPECT_EQ(*fetched->content, *wood);
    ASSERT_EQ(questions_.size(), 2U);
    answer(stone, FileState::Unknown);
    pass(2);
    const auto missing = link_.take_fetched();
    ASSERT_TRUE(missing);
    EXPECT_EQ(missing->hash, Sha256::of(*stone));
    EXPECT_FALSE(missing->content);
    EXPECT_EQ(questions_.size(), 2U);
}

TEST_F(FileErrandTest, HearsWhatTheWorldLost) {
    const auto wood = file(1);
    server_.send(kAnnsHeadset, VWFileQuestionPacket{Sha256::of(*wood), 0});
    pass();
    EXPECT_EQ(link_.take_asked(), Sha256::of(*wood));
    link_.help(Sha256::of(*wood), wood);
    pass();
    EXPECT_EQ(offers_.size(), 1U);
}

TEST_F(FileErrandTest, GoesOnWhileTheWorldLooksForAFile) {
    const auto wood = file(1);
    link_.fetch({Sha256::of(*wood), static_cast<std::uint32_t>(wood->size())});
    pass();
    answer(wood, FileState::Sought);
    pass();
    const auto fetched = link_.take_fetched();
    ASSERT_TRUE(fetched);
    EXPECT_TRUE(fetched->is_sought);
}

TEST_F(FileErrandTest, BelievesNoLies) {
    const auto wood = file(1);
    link_.fetch({Sha256::of(*wood), 20'000});
    pass();
    give(wood);
    pass();
    const auto fetched = link_.take_fetched();
    ASSERT_TRUE(fetched);
    EXPECT_FALSE(fetched->content);
}

}  // namespace
}  // namespace vw::client
