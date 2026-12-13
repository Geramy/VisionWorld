#include <VWFiles/Shelf/DiskShelf.hpp>
#include <VWFiles/Shelf/MemoryShelf.hpp>

#include "TestFolder.hpp"

#include <gtest/gtest.h>

#include <fstream>
#include <string>

namespace vw::files {
namespace {

ByteBuffer file(std::size_t size, int content) { return ByteBuffer(size, static_cast<std::byte>(content)); }

template <typename Shelf>
void keeps_each_file_once(Shelf& shelf) {
    const auto wood = file(1000, 1);
    EXPECT_EQ(shelf.keep(wood), Keeping::Kept);
    EXPECT_EQ(shelf.keep(wood), Keeping::Kept);
    EXPECT_EQ(shelf.used(), 1000U);
    EXPECT_EQ(shelf.read(Sha256::of(wood)), wood);
    EXPECT_EQ(shelf.size(Sha256::of(wood)), 1000U);
    EXPECT_FALSE(shelf.read(Sha256::of(file(1000, 2))));
    EXPECT_EQ(shelf.keep(file(1001, 2)), Keeping::Full);
    EXPECT_EQ(shelf.keep(file(1000, 2)), Keeping::Kept);
    shelf.remove(Sha256::of(wood));
    EXPECT_FALSE(shelf.read(Sha256::of(wood)));
    EXPECT_EQ(shelf.used(), 1000U);
}

TEST(FileShelfTest, MemoryKeepsEachFileOnceUntilItIsFull) {
    MemoryShelf shelf{2000};
    keeps_each_file_once(shelf);
}

TEST(FileShelfTest, DiskKeepsEachFileOnceUntilItIsFull) {
    const TestFolder folder;
    DiskShelf shelf{folder.path(), 2000};
    keeps_each_file_once(shelf);
}

TEST(FileShelfTest, DiskFindsItsFilesAgain) {
    const TestFolder folder;
    const auto wood = file(1000, 1);
    EXPECT_EQ(DiskShelf(folder.path(), 2000).keep(wood), Keeping::Kept);
    const auto name = FileName::of(Sha256::of(wood));
    const auto half = folder.path() / name.substr(0, 2) / (name + ".part");
    std::ofstream{half} << "half";
    DiskShelf shelf{folder.path(), 500};
    EXPECT_FALSE(std::filesystem::exists(half));
    EXPECT_EQ(shelf.used(), 1000U);
    EXPECT_EQ(shelf.read(Sha256::of(wood)), wood);
    EXPECT_EQ(shelf.keep(file(1, 2)), Keeping::Full);
}

TEST(FileShelfTest, DiskGivesNothingThatWasChanged) {
    const TestFolder folder;
    const auto wood = file(1000, 1);
    DiskShelf shelf{folder.path(), 2000};
    EXPECT_EQ(shelf.keep(wood), Keeping::Kept);
    const auto name = FileName::of(Sha256::of(wood));
    std::ofstream{folder.path() / name.substr(0, 2) / name} << std::string(1000, 'x');
    EXPECT_FALSE(shelf.read(Sha256::of(wood)));
    EXPECT_EQ(shelf.keep(wood), Keeping::Kept);
    EXPECT_EQ(shelf.read(Sha256::of(wood)), wood);
}

TEST(FileShelfTest, DiskLeavesSpaceToOthers) {
    const TestFolder folder;
    const auto all = std::filesystem::space(std::filesystem::temp_directory_path()).capacity;
    DiskShelf shelf{folder.path(), 2000, all};
    EXPECT_EQ(shelf.keep(file(1000, 1)), Keeping::Full);
    EXPECT_EQ(shelf.used(), 0U);
}

template <typename Shelf>
void locks_away_and_brings_back(Shelf& shelf) {
    using namespace std::chrono_literals;
    const auto wood = file(1000, 1);
    const auto hash = Sha256::of(wood);
    EXPECT_EQ(shelf.keep(wood), Keeping::Kept);
    shelf.lock_away(hash);
    EXPECT_FALSE(shelf.read(hash));
    EXPECT_FALSE(shelf.size(hash));
    EXPECT_EQ(shelf.used(), 0U);
    EXPECT_EQ(shelf.keep(wood), Keeping::Kept);
    EXPECT_EQ(shelf.read(hash), wood);
    shelf.clear_locked(ShelfList::now() + 1h);
    EXPECT_EQ(shelf.read(hash), wood);
}

TEST(FileShelfTest, MemoryLocksAwayAndBringsBack) {
    MemoryShelf shelf{2000};
    locks_away_and_brings_back(shelf);
}

TEST(FileShelfTest, DiskLocksAwayAndBringsBack) {
    const TestFolder folder;
    DiskShelf shelf{folder.path(), 2000};
    locks_away_and_brings_back(shelf);
}

TEST(FileShelfTest, WhatIsLockedStaysOnTheDiskUntilItsTimeIsOver) {
    using namespace std::chrono_literals;
    const TestFolder folder;
    const auto wood = file(1000, 1);
    const auto hash = Sha256::of(wood);
    const auto away = folder.path() / "locked" / FileName::of(hash);
    {
        DiskShelf shelf{folder.path(), 2000};
        EXPECT_EQ(shelf.keep(wood), Keeping::Kept);
        shelf.lock_away(hash);
    }
    DiskShelf shelf{folder.path(), 2000};
    EXPECT_FALSE(shelf.size(hash));
    shelf.clear_locked(ShelfList::now() - 1h);
    EXPECT_TRUE(std::filesystem::exists(away));
    shelf.clear_locked(ShelfList::now() + 1h);
    EXPECT_FALSE(std::filesystem::exists(away));
}

TEST(FileShelfTest, NamesAreTheHash) {
    const auto hash = Sha256::of(file(3, 7));
    EXPECT_EQ(FileName::read(FileName::of(hash)), hash);
    EXPECT_FALSE(FileName::read("../../etc/passwd"));
    EXPECT_FALSE(FileName::read(std::string(63, 'a') + "G"));
}

}  // namespace
}  // namespace vw::files
