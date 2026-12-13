#include <VWFiles/Bucket/BucketBooks.hpp>

#include <gtest/gtest.h>

namespace vw::files {
namespace {

using namespace std::chrono_literals;
using Step = BucketBooks::Step;
using Wish = BucketBooks::Wish;

const FileHash kWood{1};
const FileHash kStone{2};
const ShelfList::Time kNow{1'000'000s};

/// Does what is to be done, and says what it was.
std::vector<Step> work(BucketBooks& books) {
    std::vector<Step> steps;
    while (const auto task = books.next()) {
        steps.push_back(task->step);
        books.done(*task);
    }
    return steps;
}

TEST(BucketBooksTest, UploadsWhatIsNotThere) {
    BucketBooks books;
    books.found_here(kWood, 10);
    books.found_here(kStone, 20);
    books.found_there(kStone, 20, kNow);
    EXPECT_EQ(books.open(), 1U);
    EXPECT_EQ(work(books), std::vector{Step::Upload});
    EXPECT_TRUE(books.is_there(kWood));
    EXPECT_EQ(books.used(), 30U);
}

TEST(BucketBooksTest, WhatIsLockedIsUploadedFirstAndComesBack) {
    BucketBooks books;
    books.want(kWood, 10, Wish::Keep, kNow);
    books.want(kWood, 10, Wish::Lock, kNow);
    EXPECT_FALSE(books.size(kWood));
    EXPECT_EQ(work(books), (std::vector{Step::Upload, Step::SetMark}));
    EXPECT_TRUE(books.locked_before(kNow).empty());
    EXPECT_EQ(books.locked_before(kNow + 1s), std::vector{kWood});
    books.want(kWood, 10, Wish::Keep, kNow);
    EXPECT_EQ(work(books), std::vector{Step::TakeMark});
    EXPECT_EQ(books.size(kWood), 10U);
}

TEST(BucketBooksTest, TheFileGoesBeforeItsMark) {
    BucketBooks books;
    books.found_there(kWood, 10, kNow);
    books.found_mark(kWood, kNow);
    EXPECT_TRUE(books.is_locked(kWood));
    books.want(kWood, 0, Wish::Erase, kNow);
    EXPECT_EQ(work(books), (std::vector{Step::Erase, Step::TakeMark}));
    EXPECT_EQ(books.count(), 0U);
    EXPECT_EQ(books.used(), 0U);
}

TEST(BucketBooksTest, WhatWasSaidNowCountsMoreThanAnOldMark) {
    BucketBooks books;
    books.want(kWood, 10, Wish::Keep, kNow);
    books.found_there(kWood, 10, kNow);
    books.found_mark(kWood, kNow - 1h);
    EXPECT_FALSE(books.is_locked(kWood));
    EXPECT_EQ(work(books), std::vector{Step::TakeMark});
}

TEST(BucketBooksTest, AMarkWithoutItsFileGoes) {
    BucketBooks books;
    books.found_mark(kWood, kNow);
    EXPECT_EQ(work(books), std::vector{Step::TakeMark});
    EXPECT_EQ(books.count(), 0U);
}

TEST(BucketBooksTest, AnUploadThatNobodyWantsAnyMoreIsUndone) {
    BucketBooks books;
    books.want(kWood, 10, Wish::Keep, kNow);
    const auto upload = books.next();
    books.want(kWood, 0, Wish::Erase, kNow);
    EXPECT_EQ(books.count(), 0U);
    books.done(*upload);
    EXPECT_EQ(work(books), std::vector{Step::Erase});
}

TEST(BucketBooksTest, WhatIsBroughtWhileItIsErasedIsUploadedAgain) {
    BucketBooks books;
    books.found_there(kWood, 10, kNow);
    books.want(kWood, 0, Wish::Erase, kNow);
    const auto erase = books.next();
    books.want(kWood, 10, Wish::Keep, kNow);
    books.done(*erase);
    EXPECT_EQ(work(books), std::vector{Step::Upload});
}

TEST(BucketBooksTest, EachFileHasItsTurn) {
    BucketBooks books;
    books.found_here(kWood, 10);
    books.found_here(kStone, 10);
    const auto first = books.next()->hash;
    EXPECT_NE(books.next()->hash, first);
    EXPECT_EQ(books.next()->hash, first);
}

TEST(BucketBooksTest, WhatTheDiskLostIsForgotten) {
    BucketBooks books;
    books.found_here(kWood, 10);
    books.lost(kWood);
    EXPECT_FALSE(books.next());
    EXPECT_FALSE(books.size(kWood));
}

}  // namespace
}  // namespace vw::files
