#include <VWClientCore/Inventory/EntryOptions.hpp>

#include <VWShared/Inventory/HomeFolders.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>

namespace vw::client {
namespace {

using namespace inventory;
using Option = EntryOption;
using Options = std::vector<EntryOption>;

Entry own(EntryKind kind) { return {.id = EntryId{100}, .kind = kind}; }

bool offers(const Options& options, Option wanted) {
    return std::ranges::find(options, wanted) != options.end();
}

TEST(EntryOptionsTest, HomeFoldersCanOnlyBeOpened) {
    EXPECT_EQ(EntryOptions::of({.id = EntryId{5}}, false), Options{Option::Open});
    EXPECT_EQ(EntryOptions::of({.id = HomeFolders::kTrash}, false),
              (Options{Option::Open, Option::EmptyTrash}));
}

TEST(EntryOptionsTest, OffersWhatWorksForTheKind) {
    EXPECT_TRUE(offers(EntryOptions::of(own(EntryKind::Place), false), Option::GoThere));
    EXPECT_FALSE(offers(EntryOptions::of(own(EntryKind::Place), false), Option::Open));
    EXPECT_TRUE(offers(EntryOptions::of(own(EntryKind::Thing), false), Option::PlaceIt));
    EXPECT_FALSE(offers(EntryOptions::of(own(EntryKind::Thing), true), Option::PlaceIt));
    EXPECT_TRUE(offers(EntryOptions::of(own(EntryKind::Note), false), Option::Open));
    EXPECT_FALSE(offers(EntryOptions::of(own(EntryKind::Note), false), Option::GoThere));
}

TEST(EntryOptionsTest, WhatMayNotBeCopiedIsNotOffered) {
    auto chair = own(EntryKind::Thing);
    chair.allowed = Right::GiveAway;
    EXPECT_FALSE(offers(EntryOptions::of(chair, false), Option::Copy));
    EXPECT_TRUE(offers(EntryOptions::of(chair, false), Option::ThrowAway));
    EXPECT_TRUE(offers(EntryOptions::of(chair, false), Option::GiveAway));
    chair.allowed = Right::Copy;
    EXPECT_FALSE(offers(EntryOptions::of(chair, false), Option::GiveAway));
}

TEST(EntryOptionsTest, TheTrashGivesBackOrForgets) {
    EXPECT_EQ(EntryOptions::of(own(EntryKind::Thing), true),
              (Options{Option::Restore, Option::Remove}));
}

TEST(EntryOptionsTest, SeveralOfferOnlyWhatWorksForAll) {
    auto chair = own(EntryKind::Thing);
    chair.allowed = Right::GiveAway;
    const std::array both{own(EntryKind::Note), chair};
    EXPECT_EQ(EntryOptions::of(both, false),
              (Options{Option::Move, Option::Rights, Option::GiveAway, Option::ThrowAway}));
    const std::array with_home{own(EntryKind::Note), Entry{.id = EntryId{5}}};
    EXPECT_TRUE(EntryOptions::of(with_home, false).empty());
    EXPECT_TRUE(EntryOptions::of(std::span<const Entry>{}, false).empty());
}

TEST(EntryOptionsTest, EachHasAName) {
    for (int option = 0; option <= static_cast<int>(Option::EmptyTrash); ++option) {
        EXPECT_FALSE(EntryOptions::name_of(static_cast<Option>(option)).empty());
    }
}

}  // namespace
}  // namespace vw::client
