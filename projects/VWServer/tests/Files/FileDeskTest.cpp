#include "FileTown.hpp"

namespace vw::server {
namespace {

using FileDeskTest = FileTown;

TEST_F(FileDeskTest, WhatOneSendsAnotherGets) {
    const auto wood = page(1);
    offer(ann_, wood);
    EXPECT_EQ(answer(to_ann_), FileState::Wanted);
    send(ann_, wood);
    EXPECT_EQ(answer(to_ann_), FileState::Kept);
    ask(bob_, wood);
    EXPECT_EQ(hear(to_bob_).file, wood);
    offer(bob_, wood);
    EXPECT_EQ(answer(to_bob_), FileState::Kept);
}

TEST_F(FileDeskTest, GoesOnInTheMiddle) {
    const auto wood = page(1);
    ASSERT_EQ(shelf_->keep(wood), files::Keeping::Kept);
    ask(bob_, wood, 4'000);
    step();
    ByteBuffer rest;
    for (int i = 0; i < 2'000 && rest.empty(); ++i) {
        step();
        to_bob_.poll([&](PeerId, Channel, ByteView frame) {
            const auto piece = VWFilePiecePacket::parse(frame.subspan(1));
            ASSERT_TRUE(piece);
            EXPECT_EQ(piece->from(), 4'000U);
            rest.assign(piece->bytes().begin(), piece->bytes().end());
        });
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    EXPECT_EQ(rest.size(), wood.size() - 4'000);
}

TEST_F(FileDeskTest, KeepsNothingThatIsWrong) {
    const ByteBuffer rubbish(5'000, std::byte{9});
    for (const auto kind : {FileKind::Model, FileKind::Page}) {
        offer(ann_, rubbish, kind);
        EXPECT_EQ(answer(to_ann_), FileState::Wanted);
        send(ann_, rubbish);
        EXPECT_EQ(answer(to_ann_), FileState::Wrong);
    }
    // Something else than was offered.
    const auto wood = page(1);
    offer(ann_, wood);
    EXPECT_EQ(answer(to_ann_), FileState::Wanted);
    desk_->hear(server_, ann_, VWFilePiecePacket{Sha256::of(wood), 0, page(2)}, office_.books());
    EXPECT_EQ(answer(to_ann_), FileState::Wrong);
    EXPECT_EQ(shelf_->used(), 0U);
    ask(bob_, wood);
    EXPECT_EQ(answer(to_bob_), FileState::Unknown);
}

TEST_F(FileDeskTest, EveryoneMaySendAsMuchAsTheyLike) {
    shelf_ = std::make_shared<files::MemoryShelf>();
    desk_.emplace(shelf_, rules_);
    for (int i = 0; i < 300; ++i) {
        ASSERT_EQ(bring(ann_, to_ann_, page(i), FileKind::Page), FileState::Kept) << i;
    }
}

TEST_F(FileDeskTest, RefusesWhatItCannotTake) {
    bob_.set_person({});
    offer(bob_, page(1));
    EXPECT_EQ(answer(to_bob_), FileState::TooMuch);
    desk_->hear(server_, ann_, VWFileOfferPacket{Sha256::of({}), 0, FileKind::Page}, office_.books());
    EXPECT_EQ(answer(to_ann_), FileState::TooLarge);
    desk_->hear(server_, ann_, VWFileOfferPacket{{}, rules_.max_page_bytes + 1, FileKind::Page}, office_.books());
    EXPECT_EQ(answer(to_ann_), FileState::TooLarge);
    for (int i = 0; shelf_->keep(page(100 + i)) == files::Keeping::Kept; ++i) {
    }
    offer(ann_, page(1));
    EXPECT_EQ(answer(to_ann_), FileState::Wanted);
    send(ann_, page(1));
    EXPECT_EQ(answer(to_ann_), FileState::Full);
}

TEST_F(FileDeskTest, ForgetsWhoLeavesInTheMiddle) {
    rules_.max_arriving_bytes = page(1).size() + 5'000;
    desk_.emplace(shelf_, rules_);
    offer(ann_, page(1));
    desk_->hear(server_, ann_, VWFilePiecePacket{Sha256::of(page(1)), 0, ByteBuffer(5'100, std::byte{1})}, office_.books());
    offer(bob_, page(2));
    EXPECT_EQ(answer(to_bob_), FileState::Busy);
    desk_->left(kAnn);
    offer(bob_, page(2));
    EXPECT_EQ(answer(to_bob_), FileState::Wanted);
}

}  // namespace
}  // namespace vw::server
