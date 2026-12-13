#include "FileTown.hpp"

namespace vw::server {
namespace {

using BringingModelsTest = FileTown;

TEST_F(BringingModelsTest, AModelNeedsItsPagesAndIsWrittenDown) {
    const TestModel bench{1};
    EXPECT_EQ(bring(ann_, to_ann_, bench.file, FileKind::Model), FileState::Busy);
    EXPECT_FALSE(shelf_->size(Sha256::of(bench.file)));
    EXPECT_EQ(bring(ann_, to_ann_, bench.page, FileKind::Page), FileState::Kept);
    EXPECT_EQ(bring(ann_, to_ann_, bench.file, FileKind::Model), FileState::Kept);
    const auto* model = office_.all.models.find(Sha256::of(bench.file));
    ASSERT_NE(model, nullptr);
    EXPECT_EQ(model->importer, PersonId{10});
    EXPECT_EQ(model->form.triangles, 2U);
    EXPECT_EQ(model->form.made, (things::ThingSize{500, 500, 0}));
    ASSERT_EQ(model->pages.size(), 1U);
    EXPECT_EQ(model->pages.front(), (things::ModelPage{Sha256::of(bench.page), static_cast<std::uint32_t>(bench.page.size())}));
    EXPECT_EQ(bring(bob_, to_bob_, bench.file, FileKind::Model), FileState::Kept);
}

TEST_F(BringingModelsTest, AFinePageIsAPage) {
    EXPECT_TRUE(FileCheck::is_page(ByteBuffer(1U << 20U)));
    EXPECT_LE(1U << 20U, FileRules{}.max_page_bytes);
    EXPECT_FALSE(FileCheck::is_page(ByteBuffer((1U << 20U) - 16)));
}

TEST_F(BringingModelsTest, SaysWhyAModelIsNotWrittenDown) {
    const TestModel bench{1};
    ASSERT_EQ(bring(ann_, to_ann_, bench.page, FileKind::Page), FileState::Kept);
    office_.refusal = land::Refusal::ImportedEnough;
    EXPECT_EQ(bring(ann_, to_ann_, bench.file, FileKind::Model), FileState::TooMuch);
    EXPECT_TRUE(shelf_->size(Sha256::of(bench.file)));
    office_.refusal.reset();
    offer(ann_, bench.file, FileKind::Model);
    EXPECT_EQ(answer(to_ann_), FileState::Kept) << "nothing is sent twice";
    EXPECT_TRUE(office_.all.models.contains(Sha256::of(bench.file)));
}

TEST_F(BringingModelsTest, WhatIsTakenAwayLeavesThePagesOfOthers) {
    const TestModel bench{1};
    ASSERT_EQ(bring(ann_, to_ann_, bench.page, FileKind::Page), FileState::Kept);
    ASSERT_EQ(bring(ann_, to_ann_, bench.file, FileKind::Model), FileState::Kept);
    land::LandChanges taken;
    taken.models.put.push_back(*office_.all.models.find(Sha256::of(bench.file)));
    auto other = taken.models.put.front();
    other.form.file.fill(9);
    taken.models.put.front().is_taken_away = true;
    taken.models.put.push_back(other);
    office_.all.apply(taken);
    desk_->note(server_, taken, office_.all);
    ask(bob_, bench.file);
    EXPECT_EQ(answer(to_bob_), FileState::Unknown);
    EXPECT_FALSE(shelf_->size(Sha256::of(bench.file)));
    EXPECT_TRUE(shelf_->size(Sha256::of(bench.page)));
    offer(ann_, bench.file, FileKind::Model);
    EXPECT_EQ(answer(to_ann_), FileState::TakenAway);
}

}  // namespace
}  // namespace vw::server
