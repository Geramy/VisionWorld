#include "FileTown.hpp"

#include <VWShared/Avatar/SkinFile.hpp>

namespace vw::server {
namespace {

using avatar::SkinFile;

class BringingSkinsTest : public FileTown {
protected:
    BringingSkinsTest() {
        shelf_ = std::make_shared<files::MemoryShelf>(std::uint64_t{8} << 20U);
        desk_.emplace(shelf_, rules_);
        for (int i = 0; i < 3; ++i) {
            pages_.emplace_back(scan::ModelFile::page_bytes(1024), static_cast<std::byte>(i));
        }
    }

    [[nodiscard]] SkinFile skin() const {
        return {.face = Sha256::of(pages_[0]), .head = Sha256::of(pages_[1]), .body = Sha256::of(pages_[2]),
                .fine_face = {}, .fine_body = {}};
    }
    FileState bring_skin(const SkinFile& skin) { return bring(ann_, to_ann_, skin.to_bytes(), FileKind::Skin); }
    void bring_pages() {
        for (const auto& one : pages_) {
            ASSERT_EQ(bring(ann_, to_ann_, one, FileKind::Page), FileState::Kept);
        }
    }

    std::vector<ByteBuffer> pages_;
};

TEST_F(BringingSkinsTest, ASkinNeedsItsPicturesAndIsWrittenDown) {
    EXPECT_EQ(bring_skin(skin()), FileState::Busy);
    bring_pages();
    EXPECT_EQ(bring_skin(skin()), FileState::Kept);
    const auto* known = office_.all.models.find(Sha256::of(skin().to_bytes()));
    ASSERT_NE(known, nullptr);
    EXPECT_EQ(known->importer, PersonId{10});
    EXPECT_EQ(known->kind, things::ModelKind::Skin);
    EXPECT_EQ(known->pages.size(), 3U);
    ask(bob_, pages_[2]);
    EXPECT_EQ(hear(to_bob_).file, pages_[2]);
}

TEST_F(BringingSkinsTest, PicturesHaveTheSizeThatTheyShould) {
    bring_pages();
    auto small = skin();
    ASSERT_EQ(bring(ann_, to_ann_, page(7), FileKind::Page), FileState::Kept);
    small.face = Sha256::of(page(7));
    EXPECT_EQ(bring_skin(small), FileState::Busy);
    EXPECT_FALSE(office_.all.models.contains(Sha256::of(small.to_bytes())));
}

TEST_F(BringingSkinsTest, WhatIsNoSkinIsWrong) {
    bring_pages();
    auto later = skin();
    later.layout = SkinFile::kLayout + 1;
    EXPECT_EQ(bring_skin(later), FileState::Wrong);
    EXPECT_EQ(bring(ann_, to_ann_, ByteBuffer(SkinFile::kBytes), FileKind::Skin), FileState::Wrong);
    EXPECT_EQ(bring(ann_, to_ann_, ByteBuffer(SkinFile::kBytes + 1), FileKind::Skin), FileState::TooLarge);
    EXPECT_EQ(bring(ann_, to_ann_, skin().to_bytes(), FileKind::Model), FileState::Wrong);
}

}  // namespace
}  // namespace vw::server
