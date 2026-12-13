#include <VWFiles/Bucket/BucketShelf.hpp>

#include "../Shelf/TestFolder.hpp"
#include "MemoryBucket.hpp"

#include <gtest/gtest.h>

#include <string>
#include <thread>

namespace vw::files {
namespace {

using namespace std::chrono_literals;

ByteBuffer file(std::size_t size, int content) { return ByteBuffer(size, static_cast<std::byte>(content)); }
std::string name_of(const ByteBuffer& content) { return BucketNames::file(Sha256::of(content)); }
std::string mark_of(const ByteBuffer& content) { return BucketNames::mark(Sha256::of(content)); }

template <typename Condition>
[[nodiscard]] bool comes(Condition&& condition) {
    for (int i = 0; i < 1'000 && !condition(); ++i) {
        std::this_thread::sleep_for(10ms);
    }
    return condition();
}

class BucketShelfTest : public testing::Test {
protected:
    using Shelf = BucketShelf<MemoryBucket>;

    void start(std::uint64_t room = 1'000'000) {
        shelf_.reset();
        shelf_.emplace(bucket_, std::make_unique<DiskShelf>(folder_.path(), room), [this](const auto& text) {
            const std::scoped_lock lock{mutex_};
            said_.push_back(text);
        });
    }
    void lose_the_disk() {
        shelf_.reset();
        std::filesystem::remove_all(folder_.path());
    }
    [[nodiscard]] std::size_t said() {
        const std::scoped_lock lock{mutex_};
        return said_.size();
    }

    const TestFolder folder_;
    std::shared_ptr<MemoryBucket> bucket_ = std::make_shared<MemoryBucket>();
    std::mutex mutex_;
    std::vector<std::string> said_;
    std::optional<Shelf> shelf_;
};

TEST_F(BucketShelfTest, NewFilesGoToTheBucketAndComeBackFromIt) {
    start();
    for (int i = 0; i < 5; ++i) {
        EXPECT_EQ(shelf_->keep(file(1'000, i)), Keeping::Kept);
    }
    ASSERT_TRUE(comes([&] { return shelf_->state().open == 0; }));
    lose_the_disk();
    start();
    ASSERT_TRUE(comes([&] { return shelf_->state().files == 5; }));
    EXPECT_EQ(shelf_->used(), 5'000U);
    EXPECT_EQ(shelf_->read(Sha256::of(file(1'000, 3))), file(1'000, 3));
    // Now it lies on the disk again.
    bucket_->is_away = true;
    EXPECT_EQ(shelf_->read(Sha256::of(file(1'000, 3))), file(1'000, 3));
    EXPECT_FALSE(shelf_->read(Sha256::of(file(1'000, 4))));
}

TEST_F(BucketShelfTest, TheWorldGoesOnWhileTheBucketIsAway) {
    bucket_->is_away = true;
    start();
    const auto wood = file(1'000, 1);
    EXPECT_EQ(shelf_->keep(wood), Keeping::Kept);
    EXPECT_EQ(shelf_->read(Sha256::of(wood)), wood);
    ASSERT_TRUE(comes([&] { return said() == 1; }));
    EXPECT_TRUE(shelf_->state().is_away);
    // And it may stop meanwhile.
    start();
    EXPECT_EQ(shelf_->read(Sha256::of(wood)), wood);
    bucket_->is_away = false;
    ASSERT_TRUE(comes([&] { return bucket_->has(name_of(wood)); }));
    EXPECT_TRUE(comes([&] { return !shelf_->state().is_away; }));
}

TEST_F(BucketShelfTest, AsksNoMoreUntilTheBucketIsBack) {
    start();
    const auto wood = file(1'000, 1);
    EXPECT_EQ(shelf_->keep(wood), Keeping::Kept);
    ASSERT_TRUE(comes([&] { return shelf_->state().open == 0; }));
    lose_the_disk();
    start();
    ASSERT_TRUE(comes([&] { return shelf_->state().files == 1; }));
    bucket_->is_away = true;
    EXPECT_FALSE(shelf_->read(Sha256::of(wood)));
    const int before = bucket_->questions;
    for (int i = 0; i < 100; ++i) {
        EXPECT_FALSE(shelf_->read(Sha256::of(wood)));
    }
    EXPECT_LE(bucket_->questions, before + 1);
    bucket_->is_away = false;
    EXPECT_TRUE(comes([&] { return shelf_->read(Sha256::of(wood)) == wood; }));
}

TEST_F(BucketShelfTest, OnlyWhatTheBucketHasLeavesTheDisk) {
    start(2'500);
    bucket_->is_away = true;
    EXPECT_EQ(shelf_->keep(file(1'000, 1)), Keeping::Kept);
    EXPECT_EQ(shelf_->keep(file(1'000, 2)), Keeping::Kept);
    EXPECT_EQ(shelf_->keep(file(1'000, 3)), Keeping::Full);
    EXPECT_EQ(shelf_->read(Sha256::of(file(1'000, 1))), file(1'000, 1));
}

TEST_F(BucketShelfTest, LocksAwayForATimeAndBringsBack) {
    start();
    const auto wood = file(1'000, 1);
    const auto hash = Sha256::of(wood);
    EXPECT_EQ(shelf_->keep(wood), Keeping::Kept);
    shelf_->lock_away(hash);
    EXPECT_FALSE(shelf_->read(hash));
    ASSERT_TRUE(comes([&] { return bucket_->has(mark_of(wood)) && shelf_->state().open == 0; }));
    // Another server, or this one later, knows it too.
    start();
    ASSERT_TRUE(comes([&] { return shelf_->state().files == 1; }));
    EXPECT_FALSE(shelf_->read(hash));
    shelf_->clear_locked(ShelfList::now() - 1h);
    EXPECT_TRUE(bucket_->has(name_of(wood)));
    EXPECT_EQ(shelf_->keep(wood), Keeping::Kept);
    ASSERT_TRUE(comes([&] { return !bucket_->has(mark_of(wood)); }));
    EXPECT_EQ(shelf_->read(hash), wood);
}

TEST_F(BucketShelfTest, TheTimeOfALockOutlivesTheServer) {
    start();
    const auto wood = file(1'000, 1);
    EXPECT_EQ(shelf_->keep(wood), Keeping::Kept);
    shelf_->lock_away(Sha256::of(wood));
    ASSERT_TRUE(comes([&] { return bucket_->has(mark_of(wood)); }));
    bucket_->set_time(mark_of(wood), ShelfList::now() - 31 * 24h);
    start();
    ASSERT_TRUE(comes([&] { return shelf_->state().files == 1; }));
    shelf_->clear_locked(ShelfList::now() - 30 * 24h);
    EXPECT_TRUE(comes([&] { return !bucket_->has(name_of(wood)) && !bucket_->has(mark_of(wood)); }));
}

TEST_F(BucketShelfTest, RemovesForGood) {
    start();
    const auto wood = file(1'000, 1);
    EXPECT_EQ(shelf_->keep(wood), Keeping::Kept);
    ASSERT_TRUE(comes([&] { return bucket_->has(name_of(wood)); }));
    shelf_->remove(Sha256::of(wood));
    EXPECT_FALSE(shelf_->read(Sha256::of(wood)));
    EXPECT_TRUE(comes([&] { return !bucket_->has(name_of(wood)); }));
}

TEST_F(BucketShelfTest, GivesNothingThatTheBucketChanged) {
    start();
    const auto wood = file(1'000, 1);
    EXPECT_EQ(shelf_->keep(wood), Keeping::Kept);
    ASSERT_TRUE(comes([&] { return shelf_->state().open == 0; }));
    lose_the_disk();
    bucket_->spoil(name_of(wood));
    start();
    ASSERT_TRUE(comes([&] { return shelf_->state().files == 1; }));
    EXPECT_FALSE(shelf_->read(Sha256::of(wood)));
    // Somebody still has it.
    EXPECT_EQ(shelf_->keep(wood), Keeping::Kept);
    ASSERT_TRUE(comes([&] { return shelf_->state().open == 0; }));
    lose_the_disk();
    start();
    EXPECT_TRUE(comes([&] { return shelf_->read(Sha256::of(wood)) == wood; }));
}

TEST_F(BucketShelfTest, TakesWhatIsBroughtWhileTheBucketIsAway) {
    start();
    const auto wood = file(1'000, 1);
    EXPECT_EQ(shelf_->keep(wood), Keeping::Kept);
    ASSERT_TRUE(comes([&] { return shelf_->state().open == 0; }));
    lose_the_disk();
    start();
    ASSERT_TRUE(comes([&] { return shelf_->state().files == 1; }));
    bucket_->is_away = true;
    EXPECT_FALSE(shelf_->read(Sha256::of(wood)));
    EXPECT_EQ(shelf_->keep(wood), Keeping::Kept);
    EXPECT_EQ(shelf_->read(Sha256::of(wood)), wood);
}

}  // namespace
}  // namespace vw::files
