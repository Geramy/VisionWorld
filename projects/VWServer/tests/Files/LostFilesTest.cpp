#include "FileTown.hpp"

namespace vw::server {
namespace {

/// The world has written down a model, and its files are gone.
class LostFilesTest : public FileTown {
protected:
    LostFilesTest() {
        EXPECT_EQ(bring(ann_, to_ann_, model_.page, FileKind::Page), FileState::Kept);
        EXPECT_EQ(bring(ann_, to_ann_, model_.file, FileKind::Model), FileState::Kept);
        shelf_->remove(Sha256::of(model_.page));
        shelf_->remove(Sha256::of(model_.file));
    }

    const TestModel model_{3};
};

TEST_F(LostFilesTest, ComeBackFromSomebodyInside) {
    for (const auto& file : {model_.file, model_.page}) {
        ask(bob_, file);
        EXPECT_EQ(answer(to_bob_), FileState::Sought);
        const auto question = hear(to_ann_).questions;
        ASSERT_EQ(question.size(), 1U);
        EXPECT_EQ(question[0].hash(), Sha256::of(file));
        // Ann does not know what it is.
        EXPECT_EQ(bring(ann_, to_ann_, file, FileKind::Page), FileState::Kept);
        static_cast<void>(hear(to_bob_));
        ask(bob_, file);
        EXPECT_EQ(hear(to_bob_).file, file);
    }
}

TEST_F(LostFilesTest, NobodyIsAskedForWhatNoModelNeeds) {
    ask(bob_, page(9));
    EXPECT_EQ(answer(to_bob_), FileState::Unknown);
    step();
    to_ann_.poll([](PeerId, Channel, ByteView) { ADD_FAILURE() << "asked"; });
}

TEST_F(LostFilesTest, WhatWasTakenAwayIsNotSought) {
    auto taken = *office_.all.models.find(Sha256::of(model_.file));
    taken.is_taken_away = true;
    land::LandChanges changes;
    changes.models.put.push_back(taken);
    office_.all.apply(changes);
    desk_->note(server_, std::optional{changes}, office_.all);
    ask(bob_, model_.file);
    EXPECT_EQ(answer(to_bob_), FileState::Unknown);
    offer(ann_, model_.file, FileKind::Model);
    EXPECT_EQ(answer(to_ann_), FileState::TakenAway);
}

TEST_F(LostFilesTest, WrongHelpIsNotKept) {
    ask(bob_, model_.page);
    EXPECT_EQ(answer(to_bob_), FileState::Sought);
    ASSERT_EQ(hear(to_ann_).questions.size(), 1U);
    offer(ann_, model_.page);
    EXPECT_EQ(answer(to_ann_), FileState::Wanted);
    auto wrong = model_.page;
    wrong.back() ^= std::byte{1};
    for (std::size_t at = 0; at < wrong.size(); at += VWFilePiecePacket::kMaxBytes) {
        auto piece = VWFilePiecePacket::of(Sha256::of(model_.page), wrong, static_cast<std::uint32_t>(at));
        desk_->hear(server_, ann_, piece, office_.books());
    }
    EXPECT_EQ(answer(to_ann_), FileState::Wrong);
    EXPECT_FALSE(shelf_->size(Sha256::of(model_.page)));
}

}  // namespace
}  // namespace vw::server
